#!/bin/sh
# Builds and runs the host tests for firmware/common.
set -e
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/fk_common_test"
cc -std=c11 -Wall -Wextra -Werror -IInc test/test_common.c Src/*.c -lm -o "$out"
"$out"
