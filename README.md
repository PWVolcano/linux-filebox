# Linux 多功能文件工具箱 (linux-filebox)

三人操作系统实习项目。程序使用 C 语言（C99 + Linux POSIX 系统接口）编写，运行于 WSL Ubuntu 及标准 Linux 终端，集成单文件文本统计（类 `wc`）、目录详情查看（类 `ls`）与多层目录多条件搜索归档（类 `find`）三大功能，支持**中文数字交互菜单**与**命令行快捷指令**双模式。

## 需求与模块任务

- [需求分析报告](docs/requirements.md)
- [Agent 与协作开发规则](AGENTS.md)
- [GitHub Issues](https://github.com/PWVolcano/linux-filebox/issues)

| 模块 Issue | 负责源码与目标规模 | 负责人 | 任务书与开工提示词 |
| --- | --- | --- | --- |
| [#1 模块1：主控中文菜单、快捷命令分发与单文件文本统计](https://github.com/PWVolcano/linux-filebox/issues/1) | `main_wc.c`（105～115 行） | `PWVolcano`（成员 A / 组长） | [issue-1-main-wc.md](docs/tasks/issue-1-main-wc.md) |
| [#2 模块2：目录详情列表查看、权限时间格式化与汇总](https://github.com/PWVolcano/linux-filebox/issues/2) | `ls_mod.c`（140～155 行） | `Sek1ro-oka`（成员 B） | [issue-2-ls-mod.md](docs/tasks/issue-2-ls-mod.md) |
| [#3 模块3：多层目录多条件递归搜索与结果导出归档](https://github.com/PWVolcano/linux-filebox/issues/3) | `find_mod.c`（150～170 行） | `X-xu-X`（成员 C） | [issue-3-find-mod.md](docs/tasks/issue-3-find-mod.md) |
| [#4 整包联调：WSL 全流程验收、个人报告截图采集与演示准备](https://github.com/PWVolcano/linux-filebox/issues/4) | `demo_env/` 全链路验收 | `PWVolcano`（全组协同） | 见 [需求分析报告第六章](docs/requirements.md#六现场演示与验收标准) |

## 目录结构

```text
linux-filebox/
├── filebox.h                 # 公共常量与 6 个跨模块函数原型契约
├── main_wc.c                 # 模块 1：中文主菜单、快捷命令分发与单文件文本统计
├── ls_mod.c                  # 模块 2：目录详情列表查看、10 位权限与时间格式化
├── find_mod.c                # 模块 3：多层目录多条件递归搜索与结果导出
├── scripts/setup_demo_env.sh # 一键生成标准验收测试集 demo_env/
├── docs/requirements.md      # 需求分析报告
└── docs/tasks/               # 各模块开发任务书与写手开工提示词
```

## 在 WSL / Linux 中编译与启动

在 WSL Ubuntu 终端进入项目目录，依次生成标准测试目录、编译可执行程序并启动：

```bash
bash scripts/setup_demo_env.sh
gcc -Wall -Wextra -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox
./filebox
```

命令行快捷指令模式示例：

```bash
./filebox wc demo_env/hello.txt
./filebox ls demo_env -a
./filebox find demo_env .txt out_find.txt
```

## 小组 Git 与 PR 协作流程

1. 克隆仓库并在对应的 Issue 与 `docs/tasks/` 任务书中确认本人模块范围与验收标准。
2. 从最新 `origin/main` 创建本人功能分支（如 `git checkout -b feat/issue-2-ls-mod`），仅修改自己负责的 `.c` 文件。
3. 在 WSL 中编译并对着 `demo_env/` 完成自测。
4. 推送功能分支并创建指向 `main` 的 Pull Request，PR 描述写明 `Refs #<Issue号>`、核心系统调用说明及 WSL 实测输出。
5. `ubuntu-check` CI 检查通过并解决审查讨论后，以普通合并（`Create a merge commit`）方式合入 `main`。
