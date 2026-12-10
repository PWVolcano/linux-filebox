#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEMO_DIR="${ROOT_DIR}/demo_env"

rm -rf "${DEMO_DIR}"
mkdir -p "${DEMO_DIR}/sub"

# 1. hello.txt: 24 字节，共 3 行，非空有效行 2 行，单词 5 个
printf 'Hello Linux\n\nOS Lab 2026' > "${DEMO_DIR}/hello.txt"

# 2. empty.txt: 0 字节空文件
: > "${DEMO_DIR}/empty.txt"

# 3. .hidden_cfg: 6 字节隐藏文件
printf 'secret' > "${DEMO_DIR}/.hidden_cfg"

# 4. sub/note.txt: 100 字节普通文本文件
printf '%099d\n' 0 > "${DEMO_DIR}/sub/note.txt"

# 5. sub/data.bin: 2048 字节文件
dd if=/dev/zero of="${DEMO_DIR}/sub/data.bin" bs=2048 count=1 status=none

echo "标准测试目录已生成: ${DEMO_DIR}"
