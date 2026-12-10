#include "../headers/Readers/ModelReader.hpp"
#include "Hittable.cuh"
#include "../headers/Materials/Material.hpp"
#include "Ray.cuh"
#include "fastgltf/types.hpp"

#include <cstddef>
#include <fastgltf/glm_element_traits.hpp>
#include <fastgltf/parser.hpp>
#include <fastgltf/tools.hpp>

#include <glm/glm.hpp>
#include <glm/geometric.hpp>
#include <glm/matrix.hpp>
#include <glm/gtc/matrix_inverse.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <limits>
#include <span>
#include <string>
#include <type_traits>
#include <vector>

namespace {
glm::mat4 ToGlmMatrix(const fastgltf::math::nmat4x4& source) {
    glm::mat4 result(1.0f);
    for (std::size_t column = 0; column < 4; ++column) {
        for (std::size_t row = 0; row < 4; ++row) {
            result[column][row] = static_cast<float>(source[column][row]);
        }
    }
    return result;
}

std::span<const std::byte> GetImageBytes(
    const fastgltf::Asset& asset,
    const fastgltf::DataSource& source
) {
    return std::visit([&asset](const auto& data) -> std::span<const std::byte> {
        using T = std::decay_t<decltype(data)>;
        if constexpr (std::is_same_v<T, fastgltf::sources::Array>
            || std::is_same_v<T, fastgltf::sources::Vector>) {
            return {data.bytes.data(), data.bytes.size()};
        } else if constexpr (std::is_same_v<T, fastgltf::sources::ByteView>) {
            return data.bytes;
        } else if constexpr (std::is_same_v<T, fastgltf::sources::BufferView>) {
            return fastgltf::DefaultBufferDataAdapter{}(asset, data.bufferViewIndex);
        } else {
            return {};
        }
    }, source);
}

void ReadImages(
    fastgltf::Asset& asset,
    std::vector<Raytracer::TextureImage>& images
) {
    images.resize(asset.images.size());
    for (std::size_t imageIndex = 0; imageIndex < asset.images.size(); ++imageIndex) {
        const std::span<const std::byte> encoded =
            GetImageBytes(asset, asset.images[imageIndex].data);
        if (encoded.empty()
            || encoded.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            std::cerr << "Could not load glTF image " << imageIndex
                      << ": image data is unavailable or too large.\n";
            continue;
        }

        int width = 0;
        int height = 0;
        int sourceChannels = 0;
        auto* decoded = stbi_load_from_memory(
            reinterpret_cast<const stbi_uc*>(encoded.data()),
            static_cast<int>(encoded.size()),
            &width,
            &height,
            &sourceChannels,
            STBI_rgb_alpha
        );
        if (decoded == nullptr || width <= 0 || height <= 0) {
            std::cerr << "Could not decode glTF image " << imageIndex << ": "
                      << stbi_failure_reason() << '\n';
            stbi_image_free(decoded);
            continue;
        }

        const std::size_t rowBytes = static_cast<std::size_t>(width) * 4;
        if (static_cast<std::size_t>(height)
            > std::numeric_limits<std::size_t>::max() / rowBytes) {
            std::cerr << "Could not load glTF image " << imageIndex
                      << ": decoded dimensions are too large.\n";
            stbi_image_free(decoded);
            continue;
        }

        Raytracer::TextureImage& image = images[imageIndex];
        image.width = width;
        image.height = height;
        const std::size_t pixelBytes = rowBytes * static_cast<std::size_t>(height);
        image.rgba.assign(decoded, decoded + pixelBytes);
        stbi_image_free(decoded);
    }
}

void ReadTextures(
    const fastgltf::Asset& asset,
    const std::vector<Raytracer::TextureImage>& images,
    std::vector<Raytracer::Texture>& textures
) {
    textures.resize(asset.textures.size());
    for (std::size_t textureIndex = 0; textureIndex < asset.textures.size(); ++textureIndex) {
        const auto& texture = asset.textures[textureIndex];
        if (texture.imageIndex && *texture.imageIndex < images.size()
            && !images[*texture.imageIndex].rgba.empty()) {
            textures[textureIndex].imageIndex = static_cast<std::int32_t>(*texture.imageIndex);
        } else {
            std::cerr << "glTF texture " << textureIndex
                      << " has no supported, decoded image source.\n";
        }
    }
}

void AppendTriangle(
    std::uint32_t i0,
    std::uint32_t i1,
    std::uint32_t i2,
    const std::vector<glm::vec3>& positions,
    const std::vector<glm::vec3>& normals,
    const std::vector<glm::vec2>& texcoords,
    const std::size_t matIndex,
    const glm::mat4& worldTransform,
    std::vector<Raytracer::Hittable>& hittables
) {
    if (i0 >= positions.size() || i1 >= positions.size() || i2 >= positions.size()) {
        return;
    }

    Raytracer::Triangle triangle{};
    triangle.p1 = glm::vec3(worldTransform * glm::vec4(positions[i0], 1.0f));
    triangle.p2 = glm::vec3(worldTransform * glm::vec4(positions[i1], 1.0f));
    triangle.p3 = glm::vec3(worldTransform * glm::vec4(positions[i2], 1.0f));

    if (i0 < normals.size() && i1 < normals.size() && i2 < normals.size()) {
        triangle.p1Normal = normals[i0];
        triangle.p2Normal = normals[i1];
        triangle.p3Normal = normals[i2];
    }

    if (i0 < texcoords.size() && i1 < texcoords.size() && i2 < texcoords.size()) {
        triangle.uv1 = texcoords[i0];
        triangle.uv2 = texcoords[i1];
        triangle.uv3 = texcoords[i2];
        triangle.hasUVs = true;
    }

    Raytracer::Hittable hit = Raytracer::Hittable(triangle);
    hit.materialIndex = matIndex;
    hittables.push_back(hit);
}

bool IsTrianglePrimitive(fastgltf::PrimitiveType type) {
    return type == fastgltf::PrimitiveType::Triangles
        || type == fastgltf::PrimitiveType::TriangleStrip
        || type == fastgltf::PrimitiveType::TriangleFan;
}

std::vector<glm::vec3> ReadPrimitivePositions(
    fastgltf::Asset& asset,
    const fastgltf::Primitive& primitive
) {
    std::vector<glm::vec3> positions;
    const auto positionAttribute = primitive.findAttribute("POSITION");
    if (positionAttribute == primitive.attributes.end()) {
        return positions;
    }

    const auto& accessor = asset.accessors[positionAttribute->accessorIndex];
    positions.reserve(accessor.count);
    for (const glm::vec3& position : fastgltf::iterateAccessor<glm::vec3>(asset, accessor)) {
        positions.push_back(position);
    }
    return positions;
}

std::vector<glm::vec3> ReadPrimitiveNormals(
    fastgltf::Asset& asset,
    const fastgltf::Primitive& primitive,
    const glm::mat3& normalTransform
) {
    std::vector<glm::vec3> normals;
    const auto normalAttribute = primitive.findAttribute("NORMAL");
    if (normalAttribute == primitive.attributes.end()) {
        return normals;
    }

    const auto& accessor = asset.accessors[normalAttribute->accessorIndex];
    normals.reserve(accessor.count);
    for (const glm::vec3& normal : fastgltf::iterateAccessor<glm::vec3>(asset, accessor)) {
        normals.push_back(glm::normalize(normalTransform * normal));
    }
    return normals;
}

std::vector<glm::vec2> ReadPrimitiveTexcoords(
    fastgltf::Asset& asset,
    const fastgltf::Primitive& primitive
) {
    std::vector<glm::vec2> texcoords;
    const auto texcoordAttribute = primitive.findAttribute("TEXCOORD_0");
    if (texcoordAttribute == primitive.attributes.end()) {
        return texcoords;
    }

    const auto& accessor = asset.accessors[texcoordAttribute->accessorIndex];
    texcoords.reserve(accessor.count);
    for (const glm::vec2& texcoord : fastgltf::iterateAccessor<glm::vec2>(asset, accessor)) {
        texcoords.push_back(texcoord);
    }
    return texcoords;
}

std::vector<std::uint32_t> ReadPrimitiveIndices(
    fastgltf::Asset& asset,
    const fastgltf::Primitive& primitive,
    std::size_t vertexCount
) {
    std::vector<std::uint32_t> indices;
    if (primitive.indicesAccessor) {
        const auto& accessor = asset.accessors[*primitive.indicesAccessor];
        indices.reserve(accessor.count);
        for (const std::uint32_t index : fastgltf::iterateAccessor<std::uint32_t>(asset, accessor)) {
            indices.push_back(index);
        }
        return indices;
    }

    indices.reserve(vertexCount);
    for (std::size_t i = 0; i < vertexCount; ++i) {
        indices.push_back(static_cast<std::uint32_t>(i));
    }
    return indices;
}

void AppendPrimitiveTriangles(
    fastgltf::PrimitiveType type,
    const std::vector<std::uint32_t>& indices,
    const std::vector<glm::vec3>& positions,
    const std::vector<glm::vec3>& normals,
    const std::vector<glm::vec2>& texcoords,
    const std::size_t matIndex,
    const glm::mat4& worldTransform,
    std::vector<Raytracer::Hittable>& hittables
) {
    switch (type) {
        case fastgltf::PrimitiveType::Triangles:
            for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
                AppendTriangle(indices[i], indices[i + 1], indices[i + 2],
                    positions, normals, texcoords, matIndex, worldTransform, hittables);
            }
            break;
        case fastgltf::PrimitiveType::TriangleStrip:
            for (std::size_t i = 0; i + 2 < indices.size(); ++i) {
                if (i % 2 == 0) {
                    AppendTriangle(indices[i], indices[i + 1], indices[i + 2],
                        positions, normals, texcoords, matIndex, worldTransform, hittables);
                } else {
                    AppendTriangle(indices[i + 1], indices[i], indices[i + 2],
                        positions, normals, texcoords, matIndex, worldTransform, hittables);
                }
            }
            break;
        case fastgltf::PrimitiveType::TriangleFan:
            for (std::size_t i = 1; i + 1 < indices.size(); ++i) {
                AppendTriangle(indices[0], indices[i], indices[i + 1],
                    positions, normals, texcoords, matIndex, worldTransform, hittables);
            }
            break;
        default:
            break;
    }
}

void AppendMeshTriangles(
    fastgltf::Asset& asset,
    std::size_t meshIndex,
    const glm::mat4& worldTransform,
    std::size_t defaultMaterialIndex,
    std::vector<Raytracer::Hittable>& hittables
) {
    if (meshIndex >= asset.meshes.size()) {
        return;
    }

    const glm::mat3 normalTransform =
        glm::transpose(glm::inverse(glm::mat3(worldTransform)));

    for (const auto& primitive : asset.meshes[meshIndex].primitives) {
        if (!IsTrianglePrimitive(primitive.type)) {
            continue;
        }

        const std::vector<glm::vec3> positions = ReadPrimitivePositions(asset, primitive);
        if (positions.empty()) {
            continue;
        }

        const std::vector<glm::vec3> normals =
            ReadPrimitiveNormals(asset, primitive, normalTransform);
        const std::vector<glm::vec2> texcoords =
            ReadPrimitiveTexcoords(asset, primitive);
        const std::vector<std::uint32_t> indices =
            ReadPrimitiveIndices(asset, primitive, positions.size());

        const std::size_t matIndex = primitive.materialIndex
            && *primitive.materialIndex < defaultMaterialIndex
            ? *primitive.materialIndex
            : defaultMaterialIndex;

        AppendPrimitiveTriangles(
            primitive.type,
            indices,
            positions,
            normals,
            texcoords,
            matIndex,
            worldTransform,
            hittables
        );
    }
}

void AppendNodeTriangles(
    fastgltf::Asset& asset,
    std::size_t nodeIndex,
    const fastgltf::math::nmat4x4& parentTransform,
    std::size_t defaultMaterialIndex,
    std::vector<Raytracer::Hittable>& hittables
) {
    if (nodeIndex >= asset.nodes.size()) {
        return;
    }

    fastgltf::Node& node = asset.nodes[nodeIndex];
    const fastgltf::math::nmat4x4 worldTransform =
        fastgltf::getTransformMatrix(node, parentTransform);

    if (node.meshIndex) {
        AppendMeshTriangles(
            asset,
            *node.meshIndex,
            ToGlmMatrix(worldTransform),
            defaultMaterialIndex,
            hittables
        );
    }

    for (const std::size_t childIndex : node.children) {
        AppendNodeTriangles(asset, childIndex, worldTransform, defaultMaterialIndex, hittables);
    }
}

}

Raytracer::Material gltfMatToRTMat(fastgltf::Material gltfMat){
    Raytracer::Material rtMat{};

    rtMat.albedo = glm::vec3(
        gltfMat.pbrData.baseColorFactor.x(),
        gltfMat.pbrData.baseColorFactor.y(),
        gltfMat.pbrData.baseColorFactor.z()
    );
    rtMat.metallic = gltfMat.pbrData.metallicFactor;
    rtMat.roughness = gltfMat.pbrData.roughnessFactor;
    if (gltfMat.pbrData.baseColorTexture) {
        const auto& textureInfo = *gltfMat.pbrData.baseColorTexture;
        rtMat.baseColorTextureIndex = static_cast<std::int32_t>(textureInfo.textureIndex);
        if (textureInfo.texCoordIndex != 0) {
            std::cerr << "Material \"" << gltfMat.name
                      << "\" uses TEXCOORD_" << textureInfo.texCoordIndex
                      << "; only TEXCOORD_0 is currently supported.\n";
        }
    }

    // The specular-glossiness extension uses a different workflow. Approximate
    // it with a non-metallic material and convert glossiness to roughness.
    if (gltfMat.specularGlossiness) {
        rtMat.albedo = glm::vec3(
            gltfMat.specularGlossiness->diffuseFactor.x(),
            gltfMat.specularGlossiness->diffuseFactor.y(),
            gltfMat.specularGlossiness->diffuseFactor.z()
        );
        if (gltfMat.specularGlossiness->diffuseTexture) {
            rtMat.baseColorTextureIndex = static_cast<std::int32_t>(
                gltfMat.specularGlossiness->diffuseTexture->textureIndex
            );
        }
        rtMat.metallic = 0.0f;
        rtMat.roughness = 1.0f - gltfMat.specularGlossiness->glossinessFactor;
    }

    rtMat.emittedColor = glm::vec3(
        gltfMat.emissiveFactor.x() * gltfMat.emissiveStrength * 5,
        gltfMat.emissiveFactor.y() * gltfMat.emissiveStrength * 5,
        gltfMat.emissiveFactor.z() * gltfMat.emissiveStrength * 5
    );
    //temp
    if (gltfMat.clearcoat) {
        rtMat.metallic = 1.0f;
    }

    rtMat.transmission = gltfMat.transmission
        ? gltfMat.transmission->transmissionFactor
        : 0.0f;
    if (gltfMat.ior != 1.5f) {
        rtMat.transmission = 1.0f;
    }
    rtMat.IOR = gltfMat.ior;

    return rtMat;
}

std::vector<Raytracer::Material> readMaterialTable(
    const std::vector<fastgltf::Material> materials
) {
    std::vector<Raytracer::Material> matTable;

    for (const auto mat : materials) {
        matTable.push_back(gltfMatToRTMat(mat));
    }

    return matTable;
}

Scenes::ScenePrimitives FileOps::ModelReader::ReadInGltf(const std::string& filePath) {
    std::vector<Raytracer::Hittable> hittables;

    Scenes::ScenePrimitives sp;
    const std::filesystem::path path(filePath);

    auto file = fastgltf::GltfDataBuffer::FromPath(path);
    if (file.error() != fastgltf::Error::None) {
        std::cerr << "Could not read glTF file " << filePath << ": "
                  << fastgltf::getErrorMessage(file.error()) << '\n';
        return sp;
    }

    fastgltf::Parser parser(
        fastgltf::Extensions::KHR_materials_pbrSpecularGlossiness
        | fastgltf::Extensions::KHR_materials_clearcoat
        | fastgltf::Extensions::KHR_materials_ior
    );
    constexpr auto options =
        fastgltf::Options::LoadExternalBuffers | fastgltf::Options::LoadExternalImages;
    auto parsed = parser.loadGltf(file.get(), path.parent_path(), options);
    if (parsed.error() != fastgltf::Error::None) {
        std::cerr << "Could not parse glTF file " << filePath << ": "
                  << fastgltf::getErrorMessage(parsed.error()) << '\n';
        return sp;
    }

    fastgltf::Asset& asset = parsed.get();
    if (asset.scenes.empty()) {
        std::cerr << "glTF file has no scene: " << filePath << '\n';
        return sp;
    }

    const std::size_t sceneIndex = asset.defaultScene.value_or(0);
    if (sceneIndex >= asset.scenes.size()) {
        std::cerr << "glTF file has an invalid default scene: " << filePath << '\n';
        return sp;
    }

    sp.materialTable = readMaterialTable(asset.materials);
    ReadImages(asset, sp.imageTable);
    ReadTextures(asset, sp.imageTable, sp.textureTable);
    const std::size_t defaultMaterialIndex = sp.materialTable.size();
    sp.materialTable.push_back(gltfMatToRTMat(fastgltf::Material{}));

    // This imports the scene's default node transforms. Animation tracks are not evaluated.
    for (const std::size_t nodeIndex : asset.scenes[sceneIndex].nodeIndices) {
        AppendNodeTriangles(
            asset,
            nodeIndex,
            fastgltf::math::nmat4x4(),
            defaultMaterialIndex,
            hittables
        );
    }

    sp.shapeList = hittables;
    return sp;
}
