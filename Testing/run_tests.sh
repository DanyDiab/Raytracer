#!/usr/bin/env bash

set -u

usage() {
    cat <<'USAGE'
Usage: ./Testing/run_tests.sh [-cor] [-perf]

Options:
  -cor   Configure, build, and run correctness tests
  -perf  Run performance tests (not implemented yet)

With no options, both groups are selected.
USAGE
}

if (($# == 0)); then
    run_correctness=1
    run_performance_notice=1
else
    run_correctness=0
    run_performance_notice=0
fi

for flag in "$@"; do
    case "$flag" in
        -cor)
            run_correctness=1
            ;;
        -perf)
            run_performance_notice=1
            ;;
        *)
            echo "Unknown option: $flag" >&2
            usage >&2
            exit 2
            ;;
    esac
done

if (( run_correctness == 0 && run_performance_notice == 0 )); then
    usage >&2
    exit 2
fi

status=0

if (( run_correctness )); then
    script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
    repo_root="$(cd -- "$script_dir/.." && pwd)"
    cd "$repo_root" || exit 1

    cmake --preset testing || status=$?
    if (( status == 0 )); then
        cmake --build --preset testing || status=$?
    fi
    if (( status == 0 )); then
        ctest --preset testing --output-on-failure --no-tests=error || status=$?
    fi
fi

if (( run_performance_notice )); then
    echo "NOTICE: Performance tests are not implemented yet; no performance tests were run."
fi

exit "$status"
