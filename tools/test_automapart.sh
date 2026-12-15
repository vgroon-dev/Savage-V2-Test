#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$(mktemp -d "${TMPDIR:-/tmp}/gatyo-mapart-tests.XXXXXX")"
trap 'rm -rf "$OUT"' EXIT
clang++ -std=c++17 -O2 -Wall -Wextra -I "$ROOT/Apollon_Client_ImGui/app/src/main/jni" "$ROOT/tools/test_automapart.cpp" -o "$OUT/core"
"$OUT/core"
clang++ -std=c++17 -O1 -g -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined -pthread -I "$ROOT/Apollon_Client_ImGui/app/src/main/jni" -I "$ROOT/Apollon_Client_ImGui/app/src/main/jni/Includes" "$ROOT/tools/test_automapart_runtime.cpp" -o "$OUT/runtime"
# LeakSanitizer cannot inspect threads under the workspace's ptrace sandbox.
# AddressSanitizer and UndefinedBehaviorSanitizer remain enabled.
ASAN_OPTIONS=detect_leaks=0 "$OUT/runtime"
