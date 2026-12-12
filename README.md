# Linux 多功能文件工具箱 (linux-filebox)

三人操作系统实习项目。程序使用 C 语言（C99 + Linux POSIX 系统接口）编写，运行于 WSL Ubuntu 及标准 Linux 终端，集成单文件文本统计（类 `wc`）、目录详情查看（类 `ls`）与多层目录多条件搜索归档（类 `find`）三大功能，支持**中文数字交互菜单**与**命令行快捷指令**双模式。

## 需求、模块状态与验收文档

- [需求分析报告](docs/requirements.md)
- [Agent 与协作开发规则](AGENTS.md)
- [Issue #4 整包联调与 WSL 全流程验收记录（含截图）](docs/verification/issue-4.md)
- [课程现场演示指引与个人实习报告素材手册](docs/demo/issue-4-demo-guide.md)
- [GitHub Issues](https://github.com/PWVolcano/linux-filebox/issues)

| 模块 Issue | 负责源码与实际规模 | 负责人 | 状态与关联文档 |
| --- | --- | --- | --- |
| [#1 模块1：主控中文菜单、快捷命令分发与单文件文本统计](https://github.com/PWVolcano/linux-filebox/issues/1) | `main_wc.c`（126 行 / 有效 114 行） | `PWVolcano`（成员 A / 组长） | 已完成合入（[PR #5](https://github.com/PWVolcano/linux-filebox/pull/5)） · [任务书](docs/tasks/issue-1-main-wc.md) |
| [#2 模块2：目录详情列表查看、权限时间格式化与汇总](https://github.com/PWVolcano/linux-filebox/issues/2) | `ls_mod.c`（172 行 / 有效 146 行） | `Sek1ro-oka`（成员 B） | 已完成合入（[PR #6](https://github.com/PWVolcano/linux-filebox/pull/6)） · [任务书](docs/tasks/issue-2-ls-mod.md) |
| [#3 模块3：多层目录多条件递归搜索与结果导出归档](https://github.com/PWVolcano/linux-filebox/issues/3) | `find_mod.c`（323 行 / 有效 270 行） | `X-xu-X`（成员 C） | 已完成合入（[PR #7](https://github.com/PWVolcano/linux-filebox/pull/7)） · [任务书](docs/tasks/issue-3-find-mod.md) |
| [#4 整包联调：WSL 全流程验收、个人报告截图采集与演示准备](https://github.com/PWVolcano/linux-filebox/issues/4) | 全仓 641 行（有效 541 行） | `PWVolcano`（全组协同） | [验收记录](docs/verification/issue-4.md) · [演示与报告指引](docs/demo/issue-4-demo-guide.md) |

## 目录结构

```text
linux-filebox/
├── filebox.h                      # 公共常量与 6 个跨模块函数原型契约（20 行）
├── main_wc.c                      # 模块 1：中文主菜单、快捷命令分发与单文件文本统计（126 行）
├── ls_mod.c                       # 模块 2：目录详情列表查看、10 位权限与时间格式化（172 行）
├── find_mod.c                     # 模块 3：多层目录多条件递归搜索与结果导出（323 行）
├── scripts/
│   ├── setup_demo_env.sh          # 一键生成标准验收测试集 demo_env/
│   ├── verify_acceptance.sh       # F01～F06 端到端全流程自动化验收脚本
│   └── package_submission.sh      # 组长一键校验并打包 filebox-os实习材料.zip
└── docs/
    ├── requirements.md            # 需求分析报告
    ├── tasks/                     # 各模块开发任务书与写手开工提示词
    ├── verification/              # Issue #4 整包验收记录与 6 张 WSL 终端实测截图
    └── demo/                      # 课程现场三人接力演示流程与个人实习报告撰写指南
```

## 在 WSL / Linux 中编译、启动与一键验收

在 WSL Ubuntu 终端进入项目目录，依次生成标准测试目录、编译可执行程序并启动中文交互主菜单：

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

执行 `F01`～`F06` 全流程自动化验收与组长最终提交材料打包：

```bash
bash scripts/verify_acceptance.sh
bash scripts/package_submission.sh /path/to/reports_dir
```

## 小组 Git 与 PR 协作流程

1. 克隆仓库并在对应的 Issue 与 `docs/tasks/` 任务书中确认本人模块范围与验收标准。
2. 从最新 `origin/main` 创建本人功能分支（如 `git checkout -b feat/issue-2-ls-mod`），仅修改自己负责的 `.c` 文件。
3. 在 WSL 中编译并运行 `bash scripts/verify_acceptance.sh` 完成自测。
4. 推送功能分支并创建指向 `main` 的 Pull Request，PR 描述写明 `Refs #<Issue号>`、核心系统调用说明及 WSL 实测输出。
5. `ubuntu-check` CI 检查通过并解决审查讨论后，以普通合并（`Create a merge commit`）方式合入 `main`。
