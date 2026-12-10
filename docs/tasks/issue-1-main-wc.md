# Issue #1：主控中文菜单、快捷命令分发与单文件文本统计开发任务书

对应 [Issue #1](https://github.com/PWVolcano/linux-filebox/issues/1)，负责人：`PWVolcano`（成员 A / 组长）。

## 1. 目标与边界

完成 `main_wc.c` 的全部功能（对应需求报告 `F01`、`F02` 与相关 `F06` 异常拦截），有效代码量控制在 **105～115 行**。

- **只修改 `main_wc.c`**，保持 `filebox.h` 中的函数签名不变，不修改 `ls_mod.c` 和 `find_mod.c`。
- 实现逻辑保持简洁直观：全程采用循环与整型计数器，不引入递归、动态链表或外部 Shell 命令调用。

## 2. 接口契约与系统调用要求

需在 `main_wc.c` 中完整实现以下三个入口：

1. `int main(int argc, char *argv[])`
   - 无参数启动（`argc == 1`）：循环显示中文数字主菜单（`1` 文本文件统计、`2` 目录详情查看、`3` 多条件文件搜索、`0` 退出程序），读取整数选项并清理当前行残留缓冲。非法输入（如 `8`、`abc`）打印中文提示并留在主菜单；选择 `1`、`2`、`3` 分别调用 `run_wc_menu()`、`run_ls_menu()`、`run_find_menu()`；选择 `0` 打印中文结束语退出。
   - 带参数启动（`argc >= 2`）：支持 `--help` / `-h` 打印用法说明并返回 `0`；识别 `wc`、`ls`、`find` 子命令并分别转发 `run_wc_cli(argc - 2, argv + 2)`、`run_ls_cli(argc - 2, argv + 2)`、`run_find_cli(argc - 2, argv + 2)`；未知子命令打印中文用法提示并返回非 `0` 状态码。
2. `int run_wc_menu(void)`
   - 提示用户输入待统计的文本文件路径，调用核心统计函数输出结果。
3. `int run_wc_cli(int argc, char *argv[])`
   - 校验是否提供了文件路径参数（缺失时提示用法并返回非 `0`），调用同一套核心统计函数输出结果。

**Linux 系统调用要求**：
- 使用 `stat` 检查路径是否存在及是否为普通文件（`S_ISDIR` 命中时明确报错“是一个文件夹，文本统计功能仅支持普通文件”）。
- 使用 Linux 底层文件 I/O 系统调用 `open`（`O_RDONLY`）、`read`（分块缓冲读取）、`close` 逐字节扫描文件内容，统计：**总行数**（含末尾未以 `\n` 结尾的非空行）、**非空有效行数**（至少含 1 个非空白字符的行）、**英文单词数**（连续非空白字符片段）、**总字节数**。

## 3. 验收清单

- [ ] `gcc -Wall -Wextra -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox` 零错误编译通过，`main_wc.c` 有效代码不少于 100 行（目标 105～115 行）。
- [ ] 运行 `./filebox` 进入中文主菜单；输入 `8` 或 `abc` 提示输入 `0`～`3` 且不死循环；输入 `0` 正常退出。
- [ ] 运行 `bash scripts/setup_demo_env.sh` 后，统计 `demo_env/hello.txt` 输出：总行数 `3`、非空有效行数 `2`、单词数 `5`、总字节数 `24`。
- [ ] 统计 `demo_env/empty.txt` 输出：四项指标全部为 `0`。
- [ ] 输入不存在的路径 `no.txt` 提示找不到路径；输入目录 `demo_env` 提示不能对文件夹执行文本统计。
- [ ] 快捷命令 `./filebox wc demo_env/hello.txt` 直接打印统计结果并退出。

## 4. 写手开工提示词

```text
你负责实现 linux-filebox 仓库的 Issue #1：主控中文菜单、快捷命令分发与单文件文本统计（main_wc.c）。
仓库：https://github.com/PWVolcano/linux-filebox

先阅读 AGENTS.md、README.md、filebox.h、docs/requirements.md 以及 docs/tasks/issue-1-main-wc.md。
从最新 origin/main 建立独立功能分支 feat/issue-1-main-wc。

严格遵守以下约束：
1. 只修改 main_wc.c，不修改 filebox.h、ls_mod.c 和 find_mod.c。
2. 代码采用 C99 与 POSIX 系统调用（stat / open / read / close），禁止调用 system() 或 popen()，保持纯循环与整型计数的直观写法，有效代码量控制在 105～115 行。
3. 完整支持无参中文数字主菜单（含非法菜单项拦截与缓冲区清理）以及命令行快捷分发（--help / wc / ls / find）。
4. 在 WSL / Linux 下运行 bash scripts/setup_demo_env.sh 和 gcc -Wall -Wextra -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox 完成全部验收用例自测。

完成后提交并推送 feat/issue-1-main-wc 分支，创建指向 main 的 PR，正文写明 Refs #1、所用系统调用说明及 WSL 实测输出；不要直接推送 main。
```
