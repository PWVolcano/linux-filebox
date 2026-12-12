#!/usr/bin/env bash
set -euo pipefail

# 用法: bash scripts/package_submission.sh [存放三份个人报告.docx的目录，默认为当前目录]
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RAW_REPORT_DIR="${1:-${ROOT_DIR}}"
if [ ! -d "${RAW_REPORT_DIR}" ]; then
    echo "错误：报告目录不存在 -> ${RAW_REPORT_DIR}" >&2
    exit 1
fi
REPORT_DIR="$(cd "${RAW_REPORT_DIR}" && pwd)"
OUT_ZIP="${ROOT_DIR}/filebox-os实习材料.zip"
STAGE_DIR="$(mktemp -d /tmp/filebox_pkg.XXXXXX)"

cleanup() {
    rm -rf "${STAGE_DIR}"
}
trap cleanup EXIT

cd "${ROOT_DIR}"

echo "[1/4] 校验四份核心源程序完整性与编译状态..."
for src in filebox.h main_wc.c ls_mod.c find_mod.c; do
    if [ ! -f "${ROOT_DIR}/${src}" ]; then
        echo "错误：缺少源程序文件 ${src}" >&2
        exit 1
    fi
    cp "${ROOT_DIR}/${src}" "${STAGE_DIR}/"
done

gcc -Wall -Wextra -Werror -std=c99 "${STAGE_DIR}/main_wc.c" "${STAGE_DIR}/ls_mod.c" "${STAGE_DIR}/find_mod.c" -o "${STAGE_DIR}/filebox_check"
rm -f "${STAGE_DIR}/filebox_check"

echo "[2/4] 收集个人实习报告 (班级_学号_学生姓名.docx)..."
shopt -s nullglob
DOCX_FILES=("${REPORT_DIR}"/*.docx)
shopt -u nullglob

REPORT_COUNT=0
for doc in "${DOCX_FILES[@]}"; do
    base="$(basename "${doc}")"
    case "${base}" in
        *模板*|*需求分析*)
            continue
            ;;
    esac
    cp "${doc}" "${STAGE_DIR}/"
    REPORT_COUNT=$((REPORT_COUNT + 1))
    echo "  已纳入报告: ${base}"
done

if [ "${REPORT_COUNT}" -lt 3 ]; then
    echo "提示：当前共收集到 ${REPORT_COUNT} 份个人报告（三人小组正式提交需收齐 3 份 班级_学号_学生姓名.docx）。"
fi

echo "[3/4] 生成提交压缩包: ${OUT_ZIP}"
rm -f "${OUT_ZIP}"
python3 - "${STAGE_DIR}" "${OUT_ZIP}" <<'PY'
import pathlib
import sys
import zipfile

stage = pathlib.Path(sys.argv[1])
out_zip = pathlib.Path(sys.argv[2])
with zipfile.ZipFile(out_zip, "w", compression=zipfile.ZIP_DEFLATED) as zf:
    for p in sorted(stage.iterdir()):
        if p.is_file():
            zf.write(p, arcname=p.name)
PY

echo "[4/4] 打包完成，压缩包内文件清单如下："
python3 - "${OUT_ZIP}" <<'PY'
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1], "r") as zf:
    for info in zf.infolist():
        print(f"  - {info.filename} ({info.file_size} bytes)")
PY
