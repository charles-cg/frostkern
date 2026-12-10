#!/bin/sh
# Host tests for the ESP32 station's pure-C modules (no ESP-IDF needed).
set -e
cd "$(dirname "$0")"
out=$(mktemp -d)
gcc -std=c11 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined \
    -I../main test_config_sync.c ../main/config_sync.c ../main/app_uart_protocol.c \
    -lm -o "$out/config_sync"
"$out/config_sync"
rm -rf "$out"
