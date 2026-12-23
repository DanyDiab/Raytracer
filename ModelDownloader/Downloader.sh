#!/usr/bin/env bash
set -euo pipefail

# Resolve paths from this script so it works from any current directory.
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "$SCRIPT_DIR/.." && pwd)"
MANIFEST="$SCRIPT_DIR/manifest.json"
NON_CLEAN_DIR="$PROJECT_ROOT/NonClean"

if ! command -v jq >/dev/null 2>&1; then
    printf 'Error: jq is required to read the model manifest.\n' >&2
    exit 1
fi

if [[ ! -f "$MANIFEST" ]]; then
    printf 'Error: model manifest not found: %s\n' "$MANIFEST" >&2
    exit 1
fi

if ! jq -e '
    def valid_url:
        type == "string" and length > 0 and (test("[\\r\\n\\t]") | not);
    def valid_relative_path:
        type == "string"
        and test("^[A-Za-z0-9._/-]+$")
        and (split("/") | all(.[]; . != "" and . != "." and . != ".."));
    (.models | type == "array" and length > 0) and
    (([.models[].output] | length) == ([.models[].output] | unique | length)) and
    (([.models[].source.download_name] | length)
        == ([.models[].source.download_name] | unique | length)) and
    all(.models[];
        (.output | type == "string" and test("^[A-Za-z0-9._-]+\\.glb$")) and
        (.source | type == "object") and
        (.source.download_name | type == "string" and test("^[A-Za-z0-9._-]+$")) and
        (if (.source.files? != null) then
            (.source.files | type == "array" and length > 0) and
            (.source.entrypoint | valid_relative_path) and
            (([.source.files[].name] | length) == ([.source.files[].name] | unique | length)) and
            all(.source.files[]; (.name | valid_relative_path) and (.url | valid_url)) and
            ((.source | has("url")) | not) and
            ((.source.entrypoint) as $entrypoint | any(.source.files[]; .name == $entrypoint))
        else
            (.source.url | valid_url) and
            (if (.source.download_name | ascii_downcase | endswith(".zip")) then
                (.source.entrypoint | valid_relative_path)
            else
                ((.source | has("entrypoint")) | not)
            end)
        end)
    )
' "$MANIFEST" >/dev/null; then
    printf 'Error: manifest contains an invalid model source, download name, URL, or entry point.\n' >&2
    exit 1
fi

download_file() {
    local output_path="$1"
    local url="$2"
    local temporary_path

    if [[ -f "$output_path" ]]; then
        printf 'Source already downloaded: %s\n' "$output_path"
        return 0
    fi
    if [[ -e "$output_path" || -L "$output_path" ]]; then
        printf 'Error: source path exists but is not a regular file: %s\n' "$output_path" >&2
        return 1
    fi
    if ! command -v curl >/dev/null 2>&1; then
        printf 'Error: curl is required to download models.\n' >&2
        return 1
    fi

    mkdir -p "$(dirname -- "$output_path")"
    temporary_path="$(mktemp "$(dirname -- "$output_path")/.download.XXXXXX")"
    printf 'Downloading to %s from %s\n' "$output_path" "$url"
    if ! curl --fail --location --retry 3 \
        --user-agent 'RaytracerModelDownloader/1.0 (https://github.com/DanyDiab/Raytracer; path-tracer asset manager)' \
        --output "$temporary_path" "$url"; then
        rm -f -- "$temporary_path"
        return 1
    fi
    mv -- "$temporary_path" "$output_path"
}

download_model() {
    local model_json="$1"
    local output_name download_name
    output_name="$(jq -r '.output' <<< "$model_json")"
    download_name="$(jq -r '.source.download_name' <<< "$model_json")"
    local model_path="$PROJECT_ROOT/Models/$output_name"

    if [[ -f "$model_path" ]]; then
        printf 'Skipping %s; output already exists.\n' "$output_name"
        return 0
    fi
    if [[ -e "$model_path" || -L "$model_path" ]]; then
        printf 'Error: output path exists but is not a regular file: %s\n' "$model_path" >&2
        return 1
    fi

    if jq -e '.source.files | type == "array"' >/dev/null <<< "$model_json"; then
        while IFS=$'\t' read -r relative_name url; do
            download_file "$NON_CLEAN_DIR/$download_name/$relative_name" "$url"
        done < <(jq -r '.source.files[] | [.name, .url] | @tsv' <<< "$model_json")
    else
        local url
        url="$(jq -r '.source.url' <<< "$model_json")"
        download_file "$NON_CLEAN_DIR/$download_name" "$url"
    fi
}

while IFS= read -r model_json; do
    download_model "$model_json"
done < <(jq -c '.models[]' "$MANIFEST")

printf 'Model downloads complete. Sources are in %s\n' "$NON_CLEAN_DIR"
