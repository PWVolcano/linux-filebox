# Issue #4 验证记录：WSL 整包联调与全流程验收

日期：2026-12-12
验证基线：`origin/main` @ `f45b587b333664af815689b578f916951ba6e0fd`（已完整合入 PR #5 `ed90213`、PR #6 `a109bf9`、PR #7 `f45b587`）
验证分支：`feat/issue-4-demo-integration`
运行环境：Windows 11 + WSL2 Ubuntu `24.04.5 LTS`（内核 `6.18.33.2-microsoft-standard-WSL2`），编译器 `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`，Shell `GNU bash 5.2.21`

---

## 1. 模块合入状态与代码规模统计

三大功能模块均已通过 GitHub Actions `ubuntu-check` 并以普通合并（`Create a merge commit`）合入 `main`。实测各源码文件总行数与非空非注释有效代码行数如下：

| 源码文件 | 对应模块与 Issue | 负责成员 | 合入 PR / 提交 | 总行数 | 有效代码行数 |
| --- | --- | --- | --- | --- | --- |
| `filebox.h` | 公共常量与跨模块函数声明 | 全组共用 | 基线 `ddbb39d` | 20 行 | 11 行 |
| `main_wc.c` | 模块 1：双模式入口与单文件文本统计（[#1](https://github.com/PWVolcano/linux-filebox/issues/1)） | `PWVolcano`（成员 A / 组长） | [PR #5](https://github.com/PWVolcano/linux-filebox/pull/5) / `ed90213` | 126 行 | 114 行 |
| `ls_mod.c` | 模块 2：目录详情列表、权限时间格式化与汇总（[#2](https://github.com/PWVolcano/linux-filebox/issues/2)） | `Sek1ro-oka`（成员 B） | [PR #6](https://github.com/PWVolcano/linux-filebox/pull/6) / `a109bf9` | 172 行 | 146 行 |
| `find_mod.c` | 模块 3：多层目录多条件搜索与结果导出（[#3](https://github.com/PWVolcano/linux-filebox/issues/3)） | `X-xu-X`（成员 C） | [PR #7](https://github.com/PWVolcano/linux-filebox/pull/7) / `f45b587` | 323 行 | 270 行 |
| **合计** | **整包源程序** | **三人小组** | `main @ f45b587` | **641 行** | **541 行** |

---

## 2. 编译与自动化全流程验收结果

在 WSL Ubuntu 24.04 终端进入 `/mnt/d/操作系统/linux-filebox`，执行整包严格编译与自动化验收脚本：

```bash
gcc -Wall -Wextra -Werror -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox
bash scripts/verify_acceptance.sh
```

实际执行输出：

```text
[1/7] 编译检查 (GCC C99 / POSIX -Wall -Wextra -Werror)...
[2/7] 生成标准测试集 demo_env/...
标准测试目录已生成: /mnt/d/操作系统/linux-filebox/demo_env
[3/7] 验证 F01 双模式启动与帮助信息...
[4/7] 验证 F02 菜单模式单文件统计 (hello.txt & empty.txt)...
[5/7] 验证 F03 目录查看与隐藏文件开关...
[6/7] 验证 F04 多条件跨层搜索与 F05 结果导出归档...
[7/7] 验证 F06 异常输入拦截、权限跳过与安全退出...
[PASS] F01～F06 全部端到端验收断言通过！
```

编译退出码为 `0`（`0` 警告 `0` 错误），`scripts/verify_acceptance.sh` 退出码为 `0`。

---

## 3. `F01`～`F06` 验收表逐项实测记录

基于 `bash scripts/setup_demo_env.sh` 生成的标准测试集（`hello.txt` 24 字节、`empty.txt` 0 字节、`.hidden_cfg` 6 字节、`sub/note.txt` 100 字节、`sub/data.bin` 2048 字节），对照 [需求分析报告](../requirements.md#六现场演示与验收标准) 第六章逐条核验结果如下：

| 验收项 | 实际执行的输入 / 命令 | 观察到的终端输出关键数据 | 结论 |
| --- | --- | --- | --- |
| **F01** 菜单与快捷双模式 | `./filebox`（选 `0` 退出）；`./filebox --help`；`./filebox wc demo_env/hello.txt` | 无参启动显示含 `[1]`～`[3]` 与 `[0]` 的中文主菜单；`--help` 打印 4 行用法说明；快捷指令直接打印 `hello.txt` 四项统计并返回 Shell | 通过 |
| **F02** 正常文本与空文件统计 | 菜单选 `1` 依次输入 `demo_env/hello.txt`、`demo_env/empty.txt` | `hello.txt`：总行数 `3 行`、非空有效行数 `2 行`、英文单词数 `5 个`、总字节数 `24 字节`；`empty.txt`：四项全部为 `0` | 通过 |
| **F03** 目录查看与隐藏开关 | 菜单选 `2` 查看 `demo_env`（第 1 次选 `n`，第 2 次选 `y`）；运行 `./filebox ls demo_env -a` | 选 `n` 列出 `empty.txt`、`hello.txt`、`sub`（首字母 `d`），汇总 `普通文件 2 个，子目录 1 个，文件合计大小 24 字节`；选 `y` 与 `-a` 额外列出 `.hidden_cfg`，汇总 `普通文件 3 个，子目录 1 个，文件合计大小 30 字节`，均排除 `.` 与 `..` | 通过 |
| **F04** 多条件深层搜索 | 菜单选 `3` 搜索 `demo_env`：① 关键词 `.txt`、大小 `0`～`-1`、类型 `1`；② 关键词 `*`、大小 `1000`～`3000`、类型 `1` | ① 命中 `demo_env/empty.txt (0 字节)`、`demo_env/hello.txt (24 字节)`、`demo_env/sub/note.txt (100 字节)`，汇总 `共遍历目录 2 个，找到匹配项 3 个`；② 仅命中 `demo_env/sub/data.bin (2048 字节)`，汇总 `共遍历目录 2 个，找到匹配项 1 个` | 通过 |
| **F05** 搜索结果导出归档 | 在第①组搜索后选 `y` 输入 `out_find.txt`，执行 `cat out_find.txt`；另执行 `./filebox find demo_env .txt out_cli.txt` | 终端打印 `结果已成功保存至：out_find.txt`；文件内完整包含起始目录、关键词 `.txt`、大小区间、条目类型、3 条命中记录及底部汇总行 | 通过 |
| **F06** 异常拦截与权限跳过 | 主菜单输 `8` / `abc` / 空行；`F02` 输 `no.txt` 与 `demo_env`；`F03` 输 `demo_env/hello.txt`；`F04` 输最小 `500` 最大 `100` 及不存在导出目录；Linux 原生 `tmpfs` 下以 `nobody` 访问 `000` 权限文件与子目录 | 非法菜单提示 `请输入 0～3 之间的整数编号`；类型误传与缺失路径均输出对应中文错误；大小区间拦截后允许重输最大值；导出失败打印 `导出失败：无法创建或写入文件`；`nobody` 下 `wc` 输出 `当前用户无权限读取`，`find` 打印 `[跳过] 无权限访问目录` 并完成其余目录扫描 | 通过 |

---

## 4. 终端实测运行截图（供个人实习报告直接引用）

以下 6 张截图由 WSL Ubuntu 24.04 伪终端（`pty`）交互运行 `./filebox` 捕获的真实输入回显与输出字节流生成：

### 图 1：WSL 编译构建、帮助信息与中文主菜单启动（`F01`）
![图1 编译构建与双模式入口](issue-4-screenshots/01-build-and-menu.png)

### 图 2：模块 1 单文件文本统计正常与空文件验收（`F02` — 成员 A `PWVolcano`）
![图2 单文件文本统计正常与空文件验收](issue-4-screenshots/02-member-a-wc-normal.png)

### 图 3：模块 1 主菜单非法输入与无效路径拦截（`F02` / `F06` — 成员 A `PWVolcano`）
![图3 非法菜单项与无效路径拦截](issue-4-screenshots/03-member-a-wc-errors.png)

### 图 4：模块 2 目录详情列表与隐藏文件开关对比（`F03` — 成员 B `Sek1ro-oka`）
![图4 目录详情列表与隐藏文件开关对比](issue-4-screenshots/04-member-b-ls-hidden.png)

### 图 5：模块 3 多层目录多条件搜索与文本导出归档（`F04` / `F05` — 成员 C `X-xu-X`）
![图5 多层条件搜索与文本结果导出归档](issue-4-screenshots/05-member-c-find-export.png)

### 图 6：跨模块类型拦截、大小区间纠错与非特权用户无权限跳过（`F06` — 全组协同）
![图6 跨模块异常拦截与无权限子目录跳过](issue-4-screenshots/06-e2e-errors-and-permissions.png)
