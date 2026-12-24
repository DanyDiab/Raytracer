#!/usr/bin/env bash

set -u

usage() {
    cat <<'USAGE'
Usage: ./Testing/run_tests.sh [-cor] [-perf]

Options:
  -cor   Configure, build, and run correctness tests
  -perf  Build and run the performance metadata probe

With no options, both groups are selected.
USAGE
}

if (($# == 0)); then
    run_correctness=1
    run_performance=1
else
    run_correctness=0
    run_performance=0
fi

for flag in "$@"; do
    case "$flag" in
        -cor)
            run_correctness=1
            ;;
        -perf)
            run_performance=1
            ;;
        *)
            echo "Unknown option: $flag" >&2
            usage >&2
            exit 2
            ;;
    esac
done

if (( run_correctness == 0 && run_performance == 0 )); then
    usage >&2
    exit 2
fi

status=0
configured=0

if (( run_correctness || run_performance )); then
    script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
    repo_root="$(cd -- "$script_dir/.." && pwd)"
    cd "$repo_root" || exit 1

    if cmake --preset testing; then
        configured=1
    else
        status=$?
    fi
fi

if (( configured && run_correctness )); then
    if cmake --build --preset testing; then
        ctest --preset testing --output-on-failure --no-tests=error || {
            result=$?
            (( status != 0 )) || status=$result
        }
    else
        result=$?
        (( status != 0 )) || status=$result
    fi
fi

if (( configured && run_performance )); then
    if cmake --build --preset testing --target PerformanceInfo; then
        ./build-testing/PerformanceInfo || {
            result=$?
            (( status != 0 )) || status=$result
        }
    else
        result=$?
        (( status != 0 )) || status=$result
    fi
fi

exit "$status"
