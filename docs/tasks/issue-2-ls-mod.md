# Issue #2：目录详情列表查看、权限时间格式化与汇总开发任务书

对应 [Issue #2](https://github.com/PWVolcano/linux-filebox/issues/2)，负责人：`Sek1ro-oka`（成员 B）。

## 1. 目标与边界

完成 `ls_mod.c` 的全部功能（对应需求报告 `F03` 与相关 `F06` 异常拦截），有效代码量控制在 **140～155 行**。

- **只修改 `ls_mod.c`**，实现 `filebox.h` 中声明的 `run_ls_menu` 与 `run_ls_cli` 两个接口，不修改 `main_wc.c`、`find_mod.c` 和 `filebox.h`。

## 2. 接口契约与系统调用要求

1. `int run_ls_menu(void)`
   - 中文提示输入待查看的目录路径（支持 `.` 表示当前目录）及是否显示隐藏文件（`y`/`Y` 显示，`n`/`N` 不显示），调用核心目录列表函数。
2. `int run_ls_cli(int argc, char *argv[])`
   - 解析快捷命令 `./filebox ls <目录路径> [-a]`（此时传入 `run_ls_cli` 的 `argv[0]` 为 `<目录路径>`，可选 `argv[1]` 为 `-a`）。缺少目录路径或含未知选项时打印中文用法提示并返回非 `0`。

**Linux 系统调用与输出要求**：
- 使用 `stat` 校验目标路径是否存在及是否为目录（若传入普通文件，提示“是普通文件，请输入有效的文件夹路径”）。
- 使用 `opendir`、`readdir`、`closedir` 遍历目录项：
  - 始终排除 `.` 与 `..` 两个特殊目录项，防止文件/子目录汇总计数虚增。
  - 未开启隐藏文件开关时，跳过名称以 `.` 开头的所有条目；开启时予以显示并纳入底部汇总。
- 对每个展示条目调用 `stat`（或 `lstat`）提取元数据：
  - **10 位类型与权限串**：第 1 位目录为 `d`、普通文件为 `-`（其他为 `?`）；后 9 位按 `S_IRUSR`～`S_IXOTH` 转换为 `rwxr-xr-x` 格式。
  - **大小显示**：小于 `1024` 字节显示 `<N> B`，否则显示 `<N> B (<X.X> KB)` 或对齐的字节/KB 列。
  - **修改时间**：使用 `localtime` 与 `strftime` 将 `st_mtime` 格式化为 `YYYY-MM-DD HH:MM`。
- 表头为 `权限与类型 | 大小 | 最后修改时间 | 名称`；空目录显示 `（当前目录下无可见条目）`；底部打印汇总行：`共列出：普通文件 X 个，子目录 Y 个，文件合计大小 Z 字节`（`Z` 仅累加列出的普通文件字节大小）。

## 3. 验收清单

- [ ] `gcc -Wall -Wextra -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox` 零错误编译通过，`ls_mod.c` 有效代码达 140～155 行（不少于 100 行）。
- [ ] 运行 `bash scripts/setup_demo_env.sh` 后，查看 `demo_env`（不显示隐藏项）：列出 `hello.txt`、`empty.txt`、`sub` 共 3 项（`sub` 首字符为 `d`），底部汇总显示 `普通文件 2 个，子目录 1 个，文件合计大小 24 字节`。
- [ ] 查看 `demo_env`（显示隐藏项 / 运行 `./filebox ls demo_env -a`）：额外列出 `.hidden_cfg`，底部汇总变为 `普通文件 3 个，子目录 1 个，文件合计大小 30 字节`，且 `.` 与 `..` 不被计入。
- [ ] 输入不存在的目录或传入普通文件 `demo_env/hello.txt` 时，输出清晰的中文错误提示并安全返回。

## 4. 写手开工提示词

```text
你负责实现 linux-filebox 仓库的 Issue #2：目录详情列表查看、权限时间格式化与汇总（ls_mod.c）。
仓库：https://github.com/PWVolcano/linux-filebox

先阅读 AGENTS.md、README.md、filebox.h、docs/requirements.md 以及 docs/tasks/issue-2-ls-mod.md。
从最新 origin/main 建立独立功能分支 feat/issue-2-ls-mod。

严格遵守以下约束：
1. 只修改 ls_mod.c，实现 run_ls_menu(void) 与 run_ls_cli(int argc, char *argv[])，不修改其他源文件。
2. 使用 C99 与 Linux POSIX 接口（opendir / readdir / closedir / stat / localtime / strftime），禁止调用 system() 或 popen()，有效代码量控制在 140～155 行。
3. 正确格式化 10 位类型与 rwx 权限串、大小、YYYY-MM-DD HH:MM 修改时间，过滤 . 与 ..，支持隐藏文件开关并准确输出底部三项汇总。
4. 在 WSL / Linux 下运行 bash scripts/setup_demo_env.sh 和 gcc -Wall -Wextra -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox 逐条验证验收清单。

完成后提交并推送 feat/issue-2-ls-mod 分支，创建指向 main 的 PR，正文写明 Refs #2、所用系统调用说明及 WSL 实测输出；不要直接推送 main。
```
