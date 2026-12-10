# AGENTS.md

先读 `README.md`、`docs/requirements.md` 和对应模块的 `docs/tasks/issue-*.md` 任务书，按所认领的模块 Issue 开发。修改通过独立功能分支和 PR 合入 `main`，不要求另一位成员额外点击批准。

- **单文件归属边界**：三人各自负责独立的 `.c` 源文件，互不越界修改他人模块：
  - Issue #1（`PWVolcano`）：仅修改 `main_wc.c`（目标 105～115 行有效代码）。
  - Issue #2（`Sek1ro-oka`）：仅修改 `ls_mod.c`（目标 140～155 行有效代码）。
  - Issue #3（`X-xu-X`）：仅修改 `find_mod.c`（目标 150～170 行有效代码）。
  - 公共头文件 `filebox.h` 已锁定 6 个跨模块函数签名；确需增补声明时先在 Issue 说明并同步最新 `main`，禁止破坏既有签名。
- **语言与系统调用要求**：使用 C99 标准与 Linux POSIX 原生系统调用/标准库（`<unistd.h>`、`<fcntl.h>`、`<dirent.h>`、`<sys/stat.h>` 等），零第三方外部库依赖，禁止用 `system("wc ...")`、`system("ls ...")`、`system("find ...")` 或 `popen` 包装外部 Shell 命令冒充实现。
- **终端与交互语言**：所有菜单选项、输入提示、表头汇总和错误提示统一使用 UTF-8 简体中文，与 `docs/requirements.md` 第四、五、六章保持一致。
- **本地验证要求**：每次提交前在 WSL Ubuntu / Linux 终端运行 `gcc -Wall -Wextra -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox` 确保编译通过，并运行 `bash scripts/setup_demo_env.sh` 生成 `demo_env/` 标准测试集，逐项核对本模块在 `docs/requirements.md` 第六章中的验收判据。
- **Git 与 PR 合入规则**：不直接推送 `main`。从最新 `origin/main` 创建功能分支（如 `feat/issue-1-main-wc`、`feat/issue-2-ls-mod`、`feat/issue-3-find-mod`），提交推送后发起 PR，正文关联 `Refs #<Issue号>` 并附上 WSL 实测输出。PR 必须通过 `ubuntu-check` CI 编译检查并解决审查讨论，统一使用普通 Merge（`Create a merge commit`）合入 `main`，不使用 Squash 或 Rebase。`main` 禁止强推和删除，ruleset 无绕过名单，不修改规则来绕过限制。
