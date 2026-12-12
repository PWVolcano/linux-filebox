#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${ROOT_DIR}"

BIN_TMP="$(mktemp /tmp/filebox_verify.XXXXXX)"
OUT_MENU_TMP="$(mktemp /tmp/filebox_out_menu.XXXXXX)"
OUT_CLI_TMP="$(mktemp /tmp/filebox_out_cli.XXXXXX)"
PERM_DIR="$(mktemp -d /tmp/filebox_perm.XXXXXX)"
HAD_DEMO_ENV=0
if [ -d "${ROOT_DIR}/demo_env" ]; then
    HAD_DEMO_ENV=1
fi

cleanup() {
    chmod -R u+rwx "${PERM_DIR}" 2>/dev/null || true
    rm -rf "${BIN_TMP}" "${OUT_MENU_TMP}" "${OUT_CLI_TMP}" "${PERM_DIR}"
    if [ "${HAD_DEMO_ENV}" -eq 0 ]; then
        rm -rf "${ROOT_DIR}/demo_env"
    fi
}
trap cleanup EXIT

assert_contains() {
    local haystack="$1"
    local needle="$2"
    local label="$3"
    if ! printf '%s\n' "${haystack}" | grep -Fq -- "${needle}"; then
        echo "[FAIL] ${label}: 未找到预期文本 -> ${needle}" >&2
        exit 1
    fi
}

echo "[1/7] 编译检查 (GCC C99 / POSIX -Wall -Wextra -Werror)..."
gcc -Wall -Wextra -Werror -std=c99 main_wc.c ls_mod.c find_mod.c -o "${BIN_TMP}"
chmod 755 "${BIN_TMP}"

echo "[2/7] 生成标准测试集 demo_env/..."
bash scripts/setup_demo_env.sh

echo "[3/7] 验证 F01 双模式启动与帮助信息..."
OUT_HELP="$("${BIN_TMP}" --help)"
assert_contains "${OUT_HELP}" "用法说明（Linux 多功能文件工具箱）:" "F01 --help"
OUT_CLI_WC="$("${BIN_TMP}" wc demo_env/hello.txt)"
assert_contains "${OUT_CLI_WC}" "总行数        : 3 行" "F01 CLI wc total_lines"
assert_contains "${OUT_CLI_WC}" "非空有效行数  : 2 行" "F01 CLI wc valid_lines"
assert_contains "${OUT_CLI_WC}" "英文单词数    : 5 个" "F01 CLI wc words"
assert_contains "${OUT_CLI_WC}" "总字节数      : 24 字节" "F01 CLI wc bytes"

echo "[4/7] 验证 F02 菜单模式单文件统计 (hello.txt & empty.txt)..."
OUT_MENU_WC="$(printf '1\ndemo_env/hello.txt\n1\ndemo_env/empty.txt\n0\n' | "${BIN_TMP}")"
assert_contains "${OUT_MENU_WC}" "总字节数      : 24 字节" "F02 hello.txt bytes"
assert_contains "${OUT_MENU_WC}" "总行数        : 0 行" "F02 empty.txt lines"
assert_contains "${OUT_MENU_WC}" "总字节数      : 0 字节" "F02 empty.txt bytes"

echo "[5/7] 验证 F03 目录查看与隐藏文件开关..."
OUT_MENU_LS="$(printf '2\ndemo_env\nn\n2\ndemo_env\ny\n0\n' | "${BIN_TMP}")"
assert_contains "${OUT_MENU_LS}" "共列出：普通文件 2 个，子目录 1 个，文件合计大小 24 字节" "F03 hidden=n summary"
assert_contains "${OUT_MENU_LS}" ".hidden_cfg" "F03 hidden=y entry"
assert_contains "${OUT_MENU_LS}" "共列出：普通文件 3 个，子目录 1 个，文件合计大小 30 字节" "F03 hidden=y summary"
OUT_CLI_LS="$("${BIN_TMP}" ls demo_env -a)"
assert_contains "${OUT_CLI_LS}" "共列出：普通文件 3 个，子目录 1 个，文件合计大小 30 字节" "F03 CLI ls -a"

echo "[6/7] 验证 F04 多条件跨层搜索与 F05 结果导出归档..."
OUT_MENU_FIND="$(printf '3\ndemo_env\n.txt\n0\n-1\n1\ny\n%s\n3\ndemo_env\n*\n1000\n3000\n1\nn\n0\n' "${OUT_MENU_TMP}" | "${BIN_TMP}")"
assert_contains "${OUT_MENU_FIND}" "demo_env/hello.txt (24 字节)" "F04 .txt hello.txt"
assert_contains "${OUT_MENU_FIND}" "demo_env/empty.txt (0 字节)" "F04 .txt empty.txt"
assert_contains "${OUT_MENU_FIND}" "demo_env/sub/note.txt (100 字节)" "F04 .txt sub/note.txt"
assert_contains "${OUT_MENU_FIND}" "扫描完成：共遍历目录 2 个，找到匹配项 3 个" "F04 .txt summary"
assert_contains "${OUT_MENU_FIND}" "结果已成功保存至：${OUT_MENU_TMP}" "F05 menu export notice"
assert_contains "${OUT_MENU_FIND}" "demo_env/sub/data.bin (2048 字节)" "F04 size 1000..3000 data.bin"
assert_contains "${OUT_MENU_FIND}" "扫描完成：共遍历目录 2 个，找到匹配项 1 个" "F04 size 1000..3000 summary"

EXPORTED_CONTENT="$(cat "${OUT_MENU_TMP}")"
assert_contains "${EXPORTED_CONTENT}" "搜索关键词：.txt" "F05 file header"
assert_contains "${EXPORTED_CONTENT}" "demo_env/sub/note.txt (100 字节)" "F05 file hit"
assert_contains "${EXPORTED_CONTENT}" "扫描完成：共遍历目录 2 个，找到匹配项 3 个" "F05 file footer"

"${BIN_TMP}" find demo_env .txt "${OUT_CLI_TMP}" > /dev/null
assert_contains "$(cat "${OUT_CLI_TMP}")" "扫描完成：共遍历目录 2 个，找到匹配项 3 个" "F05 CLI find export"

echo "[7/7] 验证 F06 异常输入拦截、权限跳过与安全退出..."
OUT_ERR="$(printf '8\nabc\n\n1\nno.txt\n1\ndemo_env\n2\nno_dir\nn\n2\ndemo_env/hello.txt\nn\n3\ndemo_env\n.nomatch\n0\n-1\n0\n3\ndemo_env\n*\n500\n100\n3000\n1\ny\n/nonexistent_dir_xyz/out.txt\n0\n' | "${BIN_TMP}")"
assert_contains "${OUT_ERR}" "输入无效，请输入 0～3 之间的整数编号" "F06 invalid menu"
assert_contains "${OUT_ERR}" "错误：找不到指定的路径 \"no.txt\"，请检查拼写是否存在" "F06 wc missing file"
assert_contains "${OUT_ERR}" "错误：\"demo_env\" 是一个文件夹，文本统计功能仅支持普通文件" "F06 wc on folder"
assert_contains "${OUT_ERR}" "错误：\"demo_env/hello.txt\" 是普通文件，请输入有效的文件夹路径" "F06 ls on regular file"
assert_contains "${OUT_ERR}" "未找到符合条件的条目（共遍历目录 2 个，匹配 0 个）" "F06 find zero hits"
assert_contains "${OUT_ERR}" "大小范围无效：最小值须 >= 0，最大值须 >= 最小值（或填 -1 表示不限）" "F06 find min > max"
assert_contains "${OUT_ERR}" "导出失败：无法创建或写入文件 \"/nonexistent_dir_xyz/out.txt\"" "F06 export failure"
assert_contains "${OUT_ERR}" "已退出 Linux 多功能文件工具箱。" "F06 clean exit"

chmod 755 "${PERM_DIR}"
mkdir -p "${PERM_DIR}/sub_locked" "${PERM_DIR}/sub_open"
printf 'hello\n' > "${PERM_DIR}/locked.txt"
printf 'ok\n' > "${PERM_DIR}/sub_open/ok.txt"
chmod 000 "${PERM_DIR}/locked.txt" "${PERM_DIR}/sub_locked"
if [ "$(id -u)" -eq 0 ] && id nobody >/dev/null 2>&1; then
    OUT_PERM_WC="$(su -s /bin/sh nobody -c "${BIN_TMP} wc ${PERM_DIR}/locked.txt" || true)"
    OUT_PERM_FIND="$(su -s /bin/sh nobody -c "${BIN_TMP} find ${PERM_DIR} .txt" || true)"
elif [ "$(id -u)" -ne 0 ]; then
    OUT_PERM_WC="$("${BIN_TMP}" wc "${PERM_DIR}/locked.txt" || true)"
    OUT_PERM_FIND="$("${BIN_TMP}" find "${PERM_DIR}" .txt || true)"
fi
if [ -n "${OUT_PERM_WC:-}" ]; then
    assert_contains "${OUT_PERM_WC}" "错误：当前用户无权限读取" "F06 EACCES wc"
    assert_contains "${OUT_PERM_FIND}" "[跳过] 无权限访问目录：${PERM_DIR}/sub_locked" "F06 EACCES find skip"
fi

echo "[PASS] F01～F06 全部端到端验收断言通过！"
