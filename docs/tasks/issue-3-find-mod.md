# Issue #3：多层目录多条件递归搜索与结果导出归档开发任务书

对应 [Issue #3](https://github.com/PWVolcano/linux-filebox/issues/3)，负责人：`X-xu-X`（成员 C）。

## 1. 目标与边界

完成 `find_mod.c` 的全部功能（对应需求报告 `F04`、`F05` 与相关 `F06` 异常拦截），有效代码量控制在 **150～170 行**。

- **只修改 `find_mod.c`**，实现 `filebox.h` 中声明的 `run_find_menu` 与 `run_find_cli` 两个接口，不修改 `main_wc.c`、`ls_mod.c` 和 `filebox.h`。

## 2. 接口契约与系统调用要求

1. `int run_find_menu(void)`
   - 依次用中文提示读取：① 起始搜索目录；② 文件名关键词（`*` 代表不限名称）；③ 最小字节数（`>= 0`）；④ 最大字节数（`>= 最小字节数`，或 `-1` 代表不限上限；区间非法时提示原因并重输）；⑤ 条目类型编号（`0` 不限、`1` 仅普通文件、`2` 仅文件夹）。
   - 执行递归搜索并打印结果与汇总；当命中数 `> 0` 时询问是否将结果导出到文本文件（`y`/`n`），选 `y` 时读取保存文件名并写入归档文件。
2. `int run_find_cli(int argc, char *argv[])`
   - 解析快捷命令 `./filebox find <起始目录> <关键词或*> [导出文件路径]`（传入 `run_find_cli` 的 `argv[0]` 为 `<起始目录>`，`argv[1]` 为 `<关键词或*>`，可选 `argv[2]` 为 `<导出文件路径>`）。快捷模式下默认大小不限（`0` 到 `-1`）、类型不限（`0`）；若提供了第 3 个参数，搜索完成后自动同步导出至该文件。参数不足时打印中文用法提示并返回非 `0`。

**Linux 系统调用与算法要求**：
- 使用 `stat` 校验起始路径是否存在且为有效目录（误传普通文件时输出中文报错）。
- 使用 `opendir`、`readdir`、`closedir` 与 `stat` 实现目录树深度递归遍历算法：
  - 每进入一个可访问目录（含起始目录本身），`扫描目录总数 + 1`。
  - 严格跳过 `.` 与 `..` 防止无限递归；子目录无权限打开时打印 `[跳过] 无权限访问目录：<子路径>` 并继续扫描其余分支。
  - 对每个条目核对名称子串（`strstr`，关键词为 `*` 时直接通过）、字节大小区间（针对目录项，若启用了具体字节上下限，仅普通文件或按实际 `st_size` 判定，注意当类型为 `1` 仅文件时只匹配普通文件）与条目类型。
  - 每命中一项输出 `[文件] <路径> (<大小> 字节)` 或 `[目录] <路径> (<大小> 字节)`；底部打印 `扫描完成：共遍历目录 M 个，找到匹配项 N 个`（0 条命中时打印 `未找到符合条件的条目（共遍历目录 M 个，匹配 0 个）`）。
- **结果导出（`F05`）**：使用 Linux 底层文件调用 `open`（`O_WRONLY | O_CREAT | O_TRUNC`, `0644`）、`write`、`close` 将本次搜索条件、全部命中行及底部汇总写入目标 `.txt` 文件，成功后打印 `结果已成功保存至：<导出文件路径>`，打开失败时打印 `导出失败：无法创建或写入文件 "<路径>"`。

## 3. 验收清单

- [ ] `gcc -Wall -Wextra -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox` 零错误编译通过，`find_mod.c` 有效代码达 150～170 行（不少于 100 行）。
- [ ] 运行 `bash scripts/setup_demo_env.sh` 后，在 `demo_env` 下按关键词 `.txt`、大小 `0` 到 `-1`、类型 `1`（仅文件）搜索：跨层级找出 `demo_env/hello.txt`、`demo_env/empty.txt`、`demo_env/sub/note.txt` 共 3 项，汇总显示 `共遍历目录 2 个，找到匹配项 3 个`。
- [ ] 在 `demo_env` 下按关键词 `*`、大小 `1000` 到 `3000`、类型 `1` 搜索：精准只命中 `demo_env/sub/data.bin`（2048 字节）共 1 项。
- [ ] 选择导出至 `out_find.txt`（或运行 `./filebox find demo_env .txt out_find.txt`），屏幕提示保存成功，`out_find.txt` 内包含搜索条件、3 条 `.txt` 路径与汇总统计。
- [ ] 菜单中输入最小值 `500`、最大值 `100` 时拦截并提示重新输入；传入普通文件或不存在目录时给出中文报错。

## 4. 写手开工提示词

```text
你负责实现 linux-filebox 仓库的 Issue #3：多层目录多条件递归搜索与结果导出归档（find_mod.c）。
仓库：https://github.com/PWVolcano/linux-filebox

先阅读 AGENTS.md、README.md、filebox.h、docs/requirements.md 以及 docs/tasks/issue-3-find-mod.md。
从最新 origin/main 建立独立功能分支 feat/issue-3-find-mod。

严格遵守以下约束：
1. 只修改 find_mod.c，实现 run_find_menu(void) 与 run_find_cli(int argc, char *argv[])，不修改其他源文件。
2. 使用 C99 与 Linux POSIX 接口（opendir / readdir / closedir / stat / open / write / close），禁止调用 system() 或 popen()，有效代码量控制在 150～170 行。
3. 实现多层子目录递归遍历（严格跳过 . 与 ..，无权限子目录打印跳过提示不崩溃），支持关键词、大小区间、文件/目录类型三项条件筛选，以及将命中结果导出写入本地 .txt 文件。
4. 在 WSL / Linux 下运行 bash scripts/setup_demo_env.sh 和 gcc -Wall -Wextra -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox 逐条验证验收清单。

完成后提交并推送 feat/issue-3-find-mod 分支，创建指向 main 的 PR，正文写明 Refs #3、所用系统调用与递归思路说明及 WSL 实测输出；不要直接推送 main。
```
