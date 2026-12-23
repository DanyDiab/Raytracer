#include <assimp/Exporter.hpp>
#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <nlohmann/json.hpp>

#include <mz.h>
#include <mz_strm.h>
#include <mz_zip.h>
#include <mz_zip_rw.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <filesystem>

namespace {

namespace fs = std::filesystem;
using Json = nlohmann::json;

constexpr std::size_t MaxArchiveEntries = 100'000;
constexpr std::uint64_t MaxExpandedBytes = 8ULL * 1024 * 1024 * 1024;
constexpr std::uint64_t MaxEntryBytes = 4ULL * 1024 * 1024 * 1024;

enum class FileType {
    Zip,
    Glb,
    Gltf,
    Obj,
    Other
};

struct SourceFile {
    std::string name;
    std::string url;
};

struct ModelEntry {
    std::string output;
    std::string downloadName;
    std::string url;
    std::optional<std::string> entrypoint;
    std::vector<SourceFile> files;
    bool fileBundle = false;
};

class TemporaryDirectory {
public:
    explicit TemporaryDirectory(const fs::path& parent) {
        const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int attempt = 0; attempt < 20; ++attempt) {
            path_ = parent / ("model-processor-" + std::to_string(timestamp) + "-" + std::to_string(attempt));
            std::error_code error;
            if (fs::create_directory(path_, error)) {
                return;
            }
            if (error && error != std::errc::file_exists) {
                throw std::runtime_error("Could not create temporary directory: " + error.message());
            }
        }
        throw std::runtime_error("Could not allocate a unique temporary directory");
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    ~TemporaryDirectory() {
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }

    const fs::path& Path() const { return path_; }

private:
    fs::path path_;
};

class ZipReader {
public:
    explicit ZipReader(const fs::path& path) : handle_(mz_zip_reader_create()) {
        if (handle_ == nullptr) {
            throw std::runtime_error("Could not create ZIP reader");
        }
        if (mz_zip_reader_open_file(handle_, path.string().c_str()) != MZ_OK) {
            mz_zip_reader_delete(&handle_);
            throw std::runtime_error("Could not open ZIP archive: " + path.string());
        }
        open_ = true;
    }

    ZipReader(const ZipReader&) = delete;
    ZipReader& operator=(const ZipReader&) = delete;

    ~ZipReader() {
        if (open_) {
            mz_zip_reader_close(handle_);
        }
        if (handle_ != nullptr) {
            mz_zip_reader_delete(&handle_);
        }
    }

    void* Get() const { return handle_; }

    void Close() {
        if (open_) {
            const int result = mz_zip_reader_close(handle_);
            open_ = false;
            if (result != MZ_OK) {
                throw std::runtime_error("Could not close ZIP archive cleanly");
            }
        }
    }

private:
    void* handle_ = nullptr;
    bool open_ = false;
};

std::string Lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

FileType TypeFromExtension(const fs::path& path) {
    const std::string extension = Lower(path.extension().string());
    if (extension == ".zip") return FileType::Zip;
    if (extension == ".glb") return FileType::Glb;
    if (extension == ".gltf") return FileType::Gltf;
    if (extension == ".obj") return FileType::Obj;
    return FileType::Other;
}

std::string NormalizeSeparators(std::string_view value) {
    std::string normalized(value);
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    return normalized;
}

fs::path NormalizeRelativePath(std::string_view rawPath) {
    if (rawPath.empty() || rawPath.find('\0') != std::string_view::npos) {
        throw std::runtime_error("Path is empty or contains a NUL byte");
    }

    const std::string portable = NormalizeSeparators(rawPath);
    if (portable.front() == '/' || portable.starts_with("//")
        || (portable.size() >= 2 && std::isalpha(static_cast<unsigned char>(portable[0]))
            && portable[1] == ':')) {
        throw std::runtime_error("Path must be relative");
    }

    fs::path result;
    std::size_t start = 0;
    while (start <= portable.size()) {
        const std::size_t end = portable.find('/', start);
        const std::string_view component(
            portable.data() + start,
            (end == std::string::npos ? portable.size() : end) - start
        );
        if (component == "..") {
            throw std::runtime_error("Path cannot contain '..'");
        }
        if (!component.empty() && component != ".") {
            if (component.find(':') != std::string_view::npos) {
                throw std::runtime_error("Path contains a platform-specific separator");
            }
            result /= std::string(component);
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }

    if (result.empty()) {
        throw std::runtime_error("Path does not name a file");
    }
    return result;
}

bool IsWithin(const fs::path& root, const fs::path& candidate) {
    auto rootIt = root.begin();
    auto candidateIt = candidate.begin();
    for (; rootIt != root.end() && candidateIt != candidate.end(); ++rootIt, ++candidateIt) {
        if (*rootIt != *candidateIt) return false;
    }
    return rootIt == root.end();
}

fs::path ResolveCaseInsensitive(const fs::path& root, const fs::path& relative) {
    fs::path current = root;
    for (const auto& component : relative) {
        if (!fs::is_directory(current)) {
            throw std::runtime_error("Referenced asset path is missing: " + relative.string());
        }

        const std::string requested = component.string();
        const std::string wanted = Lower(component.string());
        std::optional<fs::path> exactMatch;
        std::optional<fs::path> caseMatch;
        std::size_t caseMatches = 0;
        for (const auto& item : fs::directory_iterator(current)) {
            const std::string filename = item.path().filename().string();
            if (filename == requested) {
                exactMatch = item.path();
                break;
            }
            if (Lower(filename) == wanted) {
                caseMatch = item.path();
                ++caseMatches;
            }
        }
        if (exactMatch) {
            current = *exactMatch;
        } else if (caseMatches == 1) {
            current = *caseMatch;
        } else if (caseMatches > 1) {
            throw std::runtime_error("Case-insensitive asset path is ambiguous: " + relative.string());
        } else {
            throw std::runtime_error("Referenced asset path is missing: " + relative.string());
        }
    }
    return current;
}

fs::path ResolveLocalResource(
    const fs::path& directory,
    std::string_view rawPath,
    bool createCaseAlias = false
) {
    std::string resource = NormalizeSeparators(rawPath);
    const std::size_t suffix = resource.find_first_of("?#");
    if (suffix != std::string::npos) resource.resize(suffix);

    std::string decoded;
    decoded.reserve(resource.size());
    for (std::size_t i = 0; i < resource.size(); ++i) {
        if (resource[i] != '%') {
            decoded.push_back(resource[i]);
            continue;
        }
        if (i + 2 >= resource.size()) {
            throw std::runtime_error("Malformed percent-encoding in resource path");
        }
        const auto hexValue = [](char ch) -> int {
            if (ch >= '0' && ch <= '9') return ch - '0';
            if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
            if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
            return -1;
        };
        const int high = hexValue(resource[i + 1]);
        const int low = hexValue(resource[i + 2]);
        if (high < 0 || low < 0) {
            throw std::runtime_error("Malformed percent-encoding in resource path");
        }
        decoded.push_back(static_cast<char>((high << 4) | low));
        i += 2;
    }

    const auto relative = NormalizeRelativePath(decoded);
    const auto root = fs::canonical(directory);
    const auto resolved = fs::weakly_canonical(ResolveCaseInsensitive(root, relative));
    if (!IsWithin(root, resolved)) {
        throw std::runtime_error("Referenced asset escapes the model directory: " + std::string(rawPath));
    }
    if (!fs::is_regular_file(resolved)) {
        throw std::runtime_error("Referenced asset is missing: " + resolved.string());
    }
    const fs::path expected = root / relative;
    if (createCaseAlias && expected.lexically_normal() != resolved.lexically_normal()
        && !fs::exists(expected)) {
        fs::create_directories(expected.parent_path());
        fs::copy_file(resolved, expected);
        std::cout << "Using archive asset " << resolved.filename() << " for reference "
                  << expected.filename() << '\n';
    }
    return resolved;
}

void ExtractZipFile(void* reader, const fs::path& destination, std::uint64_t expectedSize) {
    if (expectedSize > MaxEntryBytes) {
        throw std::runtime_error("ZIP entry exceeds the per-file extraction limit");
    }
    if (mz_zip_reader_entry_open(reader) != MZ_OK) {
        throw std::runtime_error("Could not open ZIP entry");
    }

    bool entryOpen = true;
    try {
        std::ofstream output(destination, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("Could not create extracted file: " + destination.string());
        }

        std::array<char, 64 * 1024> buffer{};
        std::uint64_t bytesWritten = 0;
        while (true) {
            const int read = mz_zip_reader_entry_read(reader, buffer.data(), static_cast<int>(buffer.size()));
            if (read < 0) throw std::runtime_error("Error while reading ZIP entry");
            if (read == 0) break;

            bytesWritten += static_cast<std::uint64_t>(read);
            if (bytesWritten > expectedSize || bytesWritten > MaxEntryBytes) {
                throw std::runtime_error("ZIP entry expanded beyond its declared size");
            }
            output.write(buffer.data(), read);
            if (!output) throw std::runtime_error("Could not write extracted file");
        }

        output.close();
        if (!output || bytesWritten != expectedSize) {
            throw std::runtime_error("Extracted ZIP entry size does not match its header");
        }
        const int closeResult = mz_zip_reader_entry_close(reader);
        entryOpen = false;
        if (closeResult != MZ_OK) {
            throw std::runtime_error("ZIP entry checksum validation failed");
        }
    } catch (...) {
        if (entryOpen) mz_zip_reader_entry_close(reader);
        std::error_code ignored;
        fs::remove(destination, ignored);
        throw;
    }
}

void ExtractZipArchive(const fs::path& archive, const fs::path& destination) {
    if (!fs::is_regular_file(archive)) {
        throw std::runtime_error("ZIP source does not exist: " + archive.string());
    }
    fs::create_directories(destination);
    const fs::path root = fs::canonical(destination);
    if (!fs::is_empty(root)) {
        throw std::runtime_error("ZIP extraction directory must be empty");
    }

    ZipReader zip(archive);
    void* reader = zip.Get();
    int result = mz_zip_reader_goto_first_entry(reader);
    std::size_t entries = 0;
    std::uint64_t expanded = 0;
    std::set<std::string> seen;

    while (result == MZ_OK) {
        if (++entries > MaxArchiveEntries) {
            throw std::runtime_error("ZIP archive exceeds the entry-count limit");
        }

        mz_zip_file* info = nullptr;
        if (mz_zip_reader_entry_get_info(reader, &info) != MZ_OK || info == nullptr || info->filename == nullptr) {
            throw std::runtime_error("Could not read ZIP entry metadata");
        }

        const std::string name(info->filename);
        const int directoryStatus = mz_zip_reader_entry_is_dir(reader);
        if (directoryStatus != MZ_OK && directoryStatus != MZ_EXIST_ERROR) {
            throw std::runtime_error("Could not read ZIP entry type");
        }
        const bool isDirectory = directoryStatus == MZ_OK;

        if (isDirectory && std::all_of(name.begin(), name.end(), [](char ch) {
                return ch == '.' || ch == '/' || ch == '\\';
            })) {
            result = mz_zip_reader_goto_next_entry(reader);
            continue;
        }

        const fs::path relative = NormalizeRelativePath(name);
        if (!seen.insert(relative.generic_string()).second) {
            throw std::runtime_error("ZIP archive contains duplicate normalized paths");
        }

        const std::uint16_t host = info->version_madeby >> 8;
        const std::uint32_t mode = info->external_fa >> 16;
        const std::uint32_t type = mode & 0170000;
        if ((host == 3 && type != 0 && type != 0100000 && type != 0040000)
            || (info->linkname != nullptr && info->linkname[0] != '\0')) {
            throw std::runtime_error("ZIP archive contains a link or special file entry");
        }

        const fs::path output = root / relative;
        if (!IsWithin(root, output.lexically_normal())) {
            throw std::runtime_error("ZIP entry escapes extraction directory");
        }

        if (isDirectory) {
            fs::create_directories(output);
        } else {
            if (info->uncompressed_size < 0) {
                throw std::runtime_error("ZIP entry has an invalid expanded size");
            }
            const auto size = static_cast<std::uint64_t>(info->uncompressed_size);
            if (size > MaxExpandedBytes - expanded) {
                throw std::runtime_error("ZIP archive exceeds the expanded-size limit");
            }
            fs::create_directories(output.parent_path());
            ExtractZipFile(reader, output, size);
            expanded += size;
        }
        result = mz_zip_reader_goto_next_entry(reader);
    }

    if (result != MZ_END_OF_LIST) {
        throw std::runtime_error("Could not iterate ZIP archive");
    }
    zip.Close();
}

std::vector<std::string> TokenizeReferences(std::string_view text) {
    std::vector<std::string> tokens;
    std::string token;
    char quote = '\0';
    for (char ch : text) {
        if (quote != '\0') {
            if (ch == quote) quote = '\0';
            else token.push_back(ch);
        } else if (ch == '\'' || ch == '"') {
            quote = ch;
        } else if (std::isspace(static_cast<unsigned char>(ch))) {
            if (!token.empty()) {
                tokens.push_back(std::move(token));
                token.clear();
            }
        } else {
            token.push_back(ch);
        }
    }
    if (quote != '\0') throw std::runtime_error("Unclosed quote in OBJ material library reference");
    if (!token.empty()) tokens.push_back(std::move(token));
    return tokens;
}

void ValidateObjMaterialLibraries(const fs::path& objPath, bool createCaseAliases) {
    std::ifstream input(objPath);
    if (!input) throw std::runtime_error("Could not read OBJ file: " + objPath.string());

    std::string line;
    while (std::getline(input, line)) {
        std::istringstream parser(line);
        std::string keyword;
        parser >> keyword;
        if (keyword != "mtllib") continue;

        std::string references;
        std::getline(parser >> std::ws, references);
        if (references.empty()) throw std::runtime_error("OBJ mtllib directive has no file path");

        std::vector<std::string> libraries;
        if (references.front() == '\'' || references.front() == '"') {
            libraries = TokenizeReferences(references);
        } else {
            const auto fullPath = NormalizeSeparators(references);
            std::error_code error;
            if (fs::is_regular_file(objPath.parent_path() / fullPath, error)) {
                libraries.push_back(fullPath);
            } else {
                libraries = TokenizeReferences(references);
            }
        }

        if (libraries.empty()) throw std::runtime_error("OBJ mtllib directive has no usable file path");
        for (const std::string& library : libraries) {
            const fs::path materialPath = ResolveLocalResource(
                objPath.parent_path(),
                library,
                createCaseAliases
            );
            if (createCaseAliases) {
                std::ifstream materialInput(materialPath, std::ios::binary);
                if (!materialInput) {
                    throw std::runtime_error("Could not read MTL file: " + materialPath.string());
                }
                const auto materialBegin = std::istreambuf_iterator<char>(materialInput);
                const auto materialEnd = std::istreambuf_iterator<char>();
                std::string materialText(materialBegin, materialEnd);
                const std::string originalText = materialText;
                std::replace(materialText.begin(), materialText.end(), '\\', '/');
                if (materialText != originalText) {
                    std::ofstream materialOutput(materialPath, std::ios::binary | std::ios::trunc);
                    if (!materialOutput || !(materialOutput << materialText)) {
                        throw std::runtime_error("Could not normalize MTL resource paths: " + materialPath.string());
                    }
                }
            }
        }
    }
}

std::uint32_t ReadLittleEndianU32(const unsigned char* bytes) {
    return static_cast<std::uint32_t>(bytes[0])
        | (static_cast<std::uint32_t>(bytes[1]) << 8)
        | (static_cast<std::uint32_t>(bytes[2]) << 16)
        | (static_cast<std::uint32_t>(bytes[3]) << 24);
}

void ValidateGltfJson(const Json& document, const fs::path& modelDirectory, bool createCaseAliases) {
    for (const char* collectionName : {"buffers", "images"}) {
        const auto collection = document.find(collectionName);
        if (collection == document.end()) continue;
        if (!collection->is_array()) {
            throw std::runtime_error(std::string("glTF '") + collectionName + "' must be an array");
        }
        for (const Json& resource : *collection) {
            const auto uri = resource.find("uri");
            if (uri == resource.end()) continue;
            if (!uri->is_string()) throw std::runtime_error("glTF resource URI must be a string");
            const std::string value = uri->get<std::string>();
            if (value.starts_with("data:")) continue;
            ResolveLocalResource(modelDirectory, value, createCaseAliases);
        }
    }
}

void ValidateGltfResources(const fs::path& modelPath, FileType type, bool createCaseAliases) {
    if (type == FileType::Gltf) {
        std::ifstream input(modelPath);
        if (!input) throw std::runtime_error("Could not read glTF file: " + modelPath.string());
        const Json document = Json::parse(input);
        ValidateGltfJson(document, modelPath.parent_path(), createCaseAliases);
        return;
    }

    std::ifstream input(modelPath, std::ios::binary);
    if (!input) throw std::runtime_error("Could not read GLB file: " + modelPath.string());
    std::array<unsigned char, 12> header{};
    input.read(reinterpret_cast<char*>(header.data()), header.size());
    if (input.gcount() != static_cast<std::streamsize>(header.size())
        || ReadLittleEndianU32(header.data()) != 0x46546C67
        || ReadLittleEndianU32(header.data() + 4) != 2) {
        throw std::runtime_error("Input is not a valid GLB 2 file");
    }

    const std::uint32_t totalLength = ReadLittleEndianU32(header.data() + 8);
    std::array<unsigned char, 8> chunkHeader{};
    input.read(reinterpret_cast<char*>(chunkHeader.data()), chunkHeader.size());
    if (input.gcount() != static_cast<std::streamsize>(chunkHeader.size())
        || ReadLittleEndianU32(chunkHeader.data() + 4) != 0x4E4F534A) {
        throw std::runtime_error("GLB is missing its JSON chunk");
    }

    const std::uint32_t jsonLength = ReadLittleEndianU32(chunkHeader.data());
    if (totalLength < 20 || jsonLength > totalLength - 20 || jsonLength > 64U * 1024 * 1024) {
        throw std::runtime_error("GLB JSON chunk has an invalid size");
    }
    std::string jsonText(jsonLength, '\0');
    input.read(jsonText.data(), static_cast<std::streamsize>(jsonText.size()));
    if (input.gcount() != static_cast<std::streamsize>(jsonText.size())) {
        throw std::runtime_error("GLB JSON chunk is truncated");
    }
    ValidateGltfJson(Json::parse(jsonText), modelPath.parent_path(), createCaseAliases);
}

void ValidateMaterialTextures(
    const aiScene& scene,
    const fs::path& modelDirectory,
    bool createCaseAliases
) {
    for (unsigned int materialIndex = 0; materialIndex < scene.mNumMaterials; ++materialIndex) {
        const aiMaterial* material = scene.mMaterials[materialIndex];
        for (int type = aiTextureType_NONE + 1; type <= aiTextureType_UNKNOWN; ++type) {
            const auto textureType = static_cast<aiTextureType>(type);
            const unsigned int count = material->GetTextureCount(textureType);
            for (unsigned int index = 0; index < count; ++index) {
                aiString texturePath;
                if (material->GetTexture(textureType, index, &texturePath) != AI_SUCCESS) {
                    throw std::runtime_error("Could not read a material texture reference");
                }
                const std::string value = texturePath.C_Str();
                if (value.empty() || value.front() == '*' || value.starts_with("data:")) continue;
                ResolveLocalResource(modelDirectory, value, createCaseAliases);
            }
        }
    }
}

void ValidateModelResources(
    const fs::path& path,
    FileType type,
    const aiScene& scene,
    bool createCaseAliases
) {
    if (type == FileType::Obj) ValidateObjMaterialLibraries(path, createCaseAliases);
    ValidateMaterialTextures(scene, path.parent_path(), createCaseAliases);
}

void VerifyImportedScene(const fs::path& path, FileType type) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        path.string(),
        aiProcess_Triangulate | aiProcess_ValidateDataStructure
    );
    if (scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0) {
        throw std::runtime_error("Assimp could not import " + path.string() + ": " + importer.GetErrorString());
    }
    if (scene->mNumMeshes == 0) {
        throw std::runtime_error("Model contains no mesh geometry: " + path.string());
    }
    if (type == FileType::Gltf || type == FileType::Glb) {
        ValidateGltfResources(path, type, false);
    }
    ValidateModelResources(path, type, *scene, false);
}

std::string MakeTemporarySuffix() {
    return std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
}

void PublishFile(const fs::path& temporaryOutput, const fs::path& output) {
    std::error_code error;
    fs::rename(temporaryOutput, output, error);
    if (!error) return;

    if (!fs::exists(output)) {
        throw std::runtime_error("Could not move output into Models: " + error.message());
    }

    const fs::path backup = output.parent_path()
        / (output.stem().string() + ".previous-" + MakeTemporarySuffix() + output.extension().string());
    fs::rename(output, backup);
    try {
        fs::rename(temporaryOutput, output);
        fs::remove(backup);
    } catch (...) {
        std::error_code ignored;
        if (!fs::exists(output)) fs::rename(backup, output, ignored);
        throw;
    }
}

void ConvertOrCopy(
    const fs::path& inputPath,
    FileType type,
    const fs::path& outputPath,
    bool packageInput
) {
    const fs::path temporaryOutput = outputPath.parent_path()
        / (outputPath.stem().string() + ".temporary-" + MakeTemporarySuffix() + ".glb");

    try {
        if (type == FileType::Obj) {
            ValidateObjMaterialLibraries(inputPath, packageInput);
        }
        if (type == FileType::Gltf || type == FileType::Glb) {
            ValidateGltfResources(inputPath, type, packageInput);
        }

        Assimp::Importer importer;
        const unsigned int importFlags = aiProcess_Triangulate | aiProcess_ValidateDataStructure;
        const aiScene* scene = importer.ReadFile(
            inputPath.string(),
            importFlags
        );
        if (scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0) {
            throw std::runtime_error("Assimp could not import " + inputPath.string() + ": " + importer.GetErrorString());
        }
        if (scene->mNumMeshes == 0) {
            throw std::runtime_error("Model contains no mesh geometry: " + inputPath.string());
        }
        ValidateMaterialTextures(*scene, inputPath.parent_path(), packageInput);

        switch (type) {
            case FileType::Glb:
                if (packageInput) break;
                fs::copy_file(inputPath, temporaryOutput, fs::copy_options::overwrite_existing);
                break;
            case FileType::Zip:
                throw std::runtime_error("ZIP files must be extracted before conversion");
            case FileType::Gltf:
            case FileType::Obj:
            case FileType::Other: {
                break;
            }
        }

        if (type != FileType::Glb || packageInput) {
            scene = importer.ReadFile(inputPath.string(), importFlags | aiProcess_EmbedTextures);
            if (scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0) {
                throw std::runtime_error(
                    "Assimp could not import model resources: " + std::string(importer.GetErrorString())
                );
            }
            ValidateMaterialTextures(*scene, inputPath.parent_path(), false);

            {
                Assimp::Exporter exporter;
                const aiReturn result = exporter.Export(scene, "glb2", temporaryOutput.string());
                if (result != AI_SUCCESS) {
                    throw std::runtime_error("Assimp could not export GLB: " + std::string(exporter.GetErrorString()));
                }
            }
        }

        VerifyImportedScene(temporaryOutput, FileType::Glb);
        PublishFile(temporaryOutput, outputPath);
    } catch (...) {
        std::error_code ignored;
        fs::remove(temporaryOutput, ignored);
        throw;
    }
}

std::vector<ModelEntry> ReadManifest(const fs::path& manifestPath) {
    std::ifstream input(manifestPath);
    if (!input) throw std::runtime_error("Could not open manifest: " + manifestPath.string());
    const Json manifest = Json::parse(input);
    if (!manifest.is_object() || !manifest.contains("models") || !manifest["models"].is_array()
        || manifest["models"].empty()) {
        throw std::runtime_error("Manifest must contain a non-empty models array");
    }

    std::vector<ModelEntry> models;
    std::set<std::string> outputs;
    std::set<std::string> downloads;
    for (const Json& value : manifest["models"]) {
        if (!value.is_object() || !value.contains("output") || !value["output"].is_string()
            || !value.contains("source") || !value["source"].is_object()) {
            throw std::runtime_error("Each model needs an output and source object");
        }
        const Json& source = value["source"];
        if (!source.contains("download_name") || !source["download_name"].is_string()) {
            throw std::runtime_error("Each source needs a download_name field");
        }

        ModelEntry model;
        model.output = value["output"].get<std::string>();
        model.downloadName = source["download_name"].get<std::string>();
        const fs::path outputName(model.output);
        const fs::path downloadName(model.downloadName);
        if (outputName.filename() != outputName || outputName.extension() != ".glb") {
            throw std::runtime_error("Output must be a basename ending in .glb: " + model.output);
        }
        if (downloadName.filename() != downloadName || model.downloadName.empty()
            || model.downloadName == "." || model.downloadName == "..") {
            throw std::runtime_error("download_name must be a basename: " + model.downloadName);
        }
        if (!outputs.insert(model.output).second || !downloads.insert(model.downloadName).second) {
            throw std::runtime_error("Manifest output and download names must be unique");
        }

        model.fileBundle = source.contains("files");
        if (model.fileBundle) {
            if (!source["files"].is_array() || source["files"].empty()
                || !source.contains("entrypoint") || !source["entrypoint"].is_string()
                || source.contains("url")) {
                throw std::runtime_error("File bundles need a files array and entrypoint, but no single url");
            }
            model.entrypoint = source["entrypoint"].get<std::string>();
            NormalizeRelativePath(*model.entrypoint);

            std::set<std::string> fileNames;
            for (const Json& file : source["files"]) {
                if (!file.is_object() || !file.contains("name") || !file["name"].is_string()
                    || !file.contains("url") || !file["url"].is_string()
                    || file["url"].get<std::string>().empty()) {
                    throw std::runtime_error("Each bundle file needs a relative name and URL");
                }
                const std::string name = file["name"].get<std::string>();
                const std::string normalizedName = NormalizeRelativePath(name).generic_string();
                if (!fileNames.insert(normalizedName).second) {
                    throw std::runtime_error("Bundle file names must be unique: " + name);
                }
                model.files.push_back({normalizedName, file["url"].get<std::string>()});
            }
            if (!fileNames.contains(NormalizeRelativePath(*model.entrypoint).generic_string())) {
                throw std::runtime_error("Bundle entrypoint must be listed in source.files");
            }
        } else {
            if (!source.contains("url") || !source["url"].is_string()
                || source["url"].get<std::string>().empty()) {
                throw std::runtime_error("Single-file sources need a URL");
            }
            model.url = source["url"].get<std::string>();
        }

        if (!model.fileBundle && TypeFromExtension(downloadName) == FileType::Zip) {
            if (!source.contains("entrypoint") || !source["entrypoint"].is_string()) {
                throw std::runtime_error("ZIP source requires a source.entrypoint path");
            }
            model.entrypoint = source["entrypoint"].get<std::string>();
            NormalizeRelativePath(*model.entrypoint);
        } else if (!model.fileBundle && source.contains("entrypoint")) {
            throw std::runtime_error("Only ZIP sources may specify source.entrypoint");
        }
        models.push_back(std::move(model));
    }
    return models;
}

void ProcessModel(const ModelEntry& model, const fs::path& nonCleanDirectory, const fs::path& modelsDirectory) {
    const fs::path outputPath = modelsDirectory / model.output;
    if (fs::is_regular_file(outputPath)) {
        std::cout << "Skipping " << model.output << "; output already exists.\n";
        return;
    }
    if (fs::exists(outputPath) || fs::is_symlink(outputPath)) {
        throw std::runtime_error("Output path exists but is not a regular file: " + outputPath.string());
    }

    const fs::path sourcePath = nonCleanDirectory / model.downloadName;
    if (model.fileBundle) {
        if (!fs::is_directory(sourcePath)) {
            throw std::runtime_error("Downloaded source bundle is missing: " + sourcePath.string());
        }
        const fs::path root = fs::canonical(sourcePath);
        for (const SourceFile& file : model.files) {
            const fs::path filePath = fs::weakly_canonical(root / NormalizeRelativePath(file.name));
            if (!IsWithin(root, filePath) || !fs::is_regular_file(filePath)) {
                throw std::runtime_error("Downloaded bundle file is missing: " + file.name);
            }
        }

        const fs::path inputPath = fs::weakly_canonical(root / NormalizeRelativePath(*model.entrypoint));
        if (!IsWithin(root, inputPath) || !fs::is_regular_file(inputPath)) {
            throw std::runtime_error("Bundle entry point is missing or escapes its directory: " + *model.entrypoint);
        }
        const FileType modelType = TypeFromExtension(inputPath);
        if (modelType == FileType::Zip) {
            throw std::runtime_error("Nested ZIP entry points are not supported");
        }

        fs::create_directories(modelsDirectory);
        std::cout << "Converting bundle " << model.downloadName << " (" << *model.entrypoint
                  << ") -> " << model.output << '\n';
        ConvertOrCopy(inputPath, modelType, outputPath, true);
        return;
    }

    if (!fs::is_regular_file(sourcePath)) {
        throw std::runtime_error("Downloaded source is missing: " + sourcePath.string());
    }

    fs::create_directories(modelsDirectory);
    const FileType sourceType = TypeFromExtension(sourcePath);

    switch (sourceType) {
        case FileType::Glb:
            std::cout << "Validating and copying " << model.downloadName << " -> " << model.output << '\n';
            ConvertOrCopy(sourcePath, FileType::Glb, outputPath, false);
            return;
        case FileType::Zip: {
            TemporaryDirectory extracted(fs::temp_directory_path());
            ExtractZipArchive(sourcePath, extracted.Path());
            const fs::path inputPath = extracted.Path() / NormalizeRelativePath(*model.entrypoint);
            const fs::path canonicalInput = fs::weakly_canonical(inputPath);
            if (!IsWithin(fs::canonical(extracted.Path()), canonicalInput)
                || !fs::is_regular_file(canonicalInput)) {
                throw std::runtime_error("ZIP entry point is missing or escapes the archive: " + *model.entrypoint);
            }

            const FileType modelType = TypeFromExtension(canonicalInput);
            if (modelType == FileType::Zip) {
                throw std::runtime_error("Nested ZIP entry points are not supported");
            }
            std::cout << "Converting " << model.downloadName << " (" << *model.entrypoint
                      << ") -> " << model.output << '\n';
            ConvertOrCopy(canonicalInput, modelType, outputPath, true);
            return;
        }
        case FileType::Gltf:
        case FileType::Obj:
        case FileType::Other:
            throw std::runtime_error(
                "Direct sources must be GLB; package other formats in a ZIP: " + model.downloadName
            );
    }
}

} // namespace

int main(int argc, char** argv) {
    if (argc > 2 || (argc == 2 && (std::string_view(argv[1]) == "--help" || std::string_view(argv[1]) == "-h"))) {
        std::cout << "Usage: ModelProcessor [ModelDownloader/manifest.json]\n";
        return argc > 2 ? 2 : 0;
    }

    try {
        const fs::path manifestPath = fs::absolute(argc == 2 ? argv[1] : "ModelDownloader/manifest.json");
        const fs::path projectRoot = manifestPath.parent_path().parent_path();
        const auto models = ReadManifest(manifestPath);
        const fs::path nonCleanDirectory = projectRoot / "NonClean";
        const fs::path modelsDirectory = projectRoot / "Models";

        for (const ModelEntry& model : models) {
            ProcessModel(model, nonCleanDirectory, modelsDirectory);
        }
        std::cout << "Model processing complete. GLB assets are in " << modelsDirectory << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Model processing failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
