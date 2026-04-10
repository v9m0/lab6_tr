#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="${PROJECT_DIR:-/workspace}"
BUILD_DIR="${BUILD_DIR:-/tmp/classlang-build}"
BIN="${BIN:-${BUILD_DIR}/main}"
TEST_SCRIPT="${TEST_SCRIPT:-${PROJECT_DIR}/examples/run_tests.sh}"
MODE="${1:-test}"

detect_jobs() {
  if command -v nproc >/dev/null 2>&1; then
    nproc
  elif command -v sysctl >/dev/null 2>&1; then
    sysctl -n hw.logicalcpu 2>/dev/null || echo 1
  else
    echo 1
  fi
}

strip_crlf() {
  if sed --version >/dev/null 2>&1; then
    sed -i 's/\r$//' "$1"
  else
    sed -i '' $'s/\r$//' "$1"
  fi
}

build_translator() {
  echo "=== Сборка проекта ==="
  cmake -S "$PROJECT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
  cmake --build "$BUILD_DIR" --parallel "$(detect_jobs)"
  echo ""
  echo "=== Сборка завершена ==="
  echo ""
}

run_tests_script() {
  if [[ ! -f "$TEST_SCRIPT" ]]; then
    echo "Test script not found: $TEST_SCRIPT"
    exit 1
  fi

  strip_crlf "$TEST_SCRIPT"
  bash "$TEST_SCRIPT" "$BIN"
}

if [[ "$#" -gt 0 ]]; then
  shift
fi

case "$MODE" in
  bash|sh)
    exec /bin/bash "$@"
    ;;
  run)
    if [[ "$#" -lt 1 ]]; then
      echo "Usage: run <path-to-input-file>"
      echo "Example: run /workspace/examples/valid/basic.example"
      exit 1
    fi
    build_translator
    exec "$BIN" "$1"
    ;;
  test)
    build_translator
    run_tests_script
    ;;
  *)
    build_translator
    exec "$BIN" "$MODE" "$@"
    ;;
esac
