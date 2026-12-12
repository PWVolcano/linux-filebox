# Issue #4 课程现场演示指引与个人实习报告素材手册

本手册基于 `main @ f45b587` 已合入的三人完整源码编写，用于学 10-315 现场共同演示以及三位成员各自撰写 `班级_学号_学生姓名.docx` 个人实习报告。整包验收证据与运行截图位于 [Issue #4 验证记录](../verification/issue-4.md)。

---

## 1. 现场演示前 30 秒环境初始化

打开笔记本上的 **Ubuntu (WSL)** 终端（或机房 Linux 终端），依次执行以下 3 条命令完成测试集重建与现场编译：

```bash
cd /mnt/d/操作系统/linux-filebox
bash scripts/setup_demo_env.sh
gcc -Wall -Wextra -std=c99 main_wc.c ls_mod.c find_mod.c -o filebox
```

---

## 2. 三人现场接力演示步骤与答辩问答要点

三位成员共用同一个终端窗口依次接力，全程覆盖 `F01`～`F06` 全部考核点：

### 第一棒：成员 A（`PWVolcano` / 组长）—— 演示主控入口与文本统计（`main_wc.c`）

1. **现场操作**：
   - 运行 `./filebox` 进入中文主菜单；故意先输入 `8` 回车、再输入 `abc` 回车，展示非法输入拦截且不死循环。
   - 输入 `1` 选择文本统计，依次输入 `demo_env/hello.txt`（输出 3 行、2 有效行、5 单词、24 字节）、`demo_env/empty.txt`（四项全 0）、以及文件夹名 `demo_env`（展示拦截对文件夹做文本统计）。
2. **老师提问应答要点**：
   - **用了哪些 Linux 系统调用？** 先用 `stat` 检查路径是否存在并靠 `S_ISDIR` 拦截文件夹，再用 `open(path, O_RDONLY)` 打开文件得到整数文件描述符 `fd`，循环调用 `read(fd, buf, 4096)` 把字节分块读进内存逐字符扫描，最后 `close(fd)` 释放描述符。
   - **为什么末尾没敲回车的最后一行也能算对？** 代码里维护了 `line_has_char` 标志，只要当前行读到过字符但文件结束时没遇到 `\n`，退出循环后补加 1 行。

### 第二棒：成员 B（`Sek1ro-oka`）—— 演示目录详情查看与隐藏项开关（`ls_mod.c`）

1. **现场操作**：
   - 在刚才的主菜单接着输入 `2`，路径填 `demo_env`，隐藏文件选 `n`（展示 2 个文件、1 个子目录 `sub`、总计 24 字节）。
   - 再次输入 `2`，路径填 `demo_env`，隐藏文件选 `y`（展示多出 6 字节的 `.hidden_cfg`，总计变为 3 个文件、30 字节）。
   - 再次输入 `2`，路径故意填普通文件 `demo_env/hello.txt`，展示“是普通文件，请输入有效的文件夹路径”报错。
2. **老师提问应答要点**：
   - **目录是怎么遍历的？权限字符怎么来的？** 用 `opendir` 打开目录流，循环调 `readdir` 取出每项的名字 `d_name`，跳过 `.` 和 `..` 后拼接路径调用 `stat` 拿到 `struct stat` 结构体。`st_mode` 字段里存着类型宏（`S_ISDIR` 判断是不是 `d`）和 9 个权限比特位（`S_IRUSR` 到 `S_IXOTH`），通过按位与 `&` 运算转成 `rwxr-xr-x` 字符串；`st_mtime` 时间戳用 `localtime` 和 `strftime` 转成年月日时分。

### 第三棒：成员 C（`X-xu-X`）—— 演示多层条件搜索、结果导出与快捷模式（`find_mod.c`）

1. **现场操作**：
   - 在主菜单输入 `3`，起始目录填 `demo_env`，关键词填 `.txt`，最小字节填 `0`，最大字节填 `-1`，类型填 `1`（跨层找出 `demo_env` 和 `demo_env/sub` 下的 3 个 `.txt` 文件，汇总遍历 2 个目录、匹配 3 项）；询问导出时输入 `y`，文件名填 `out_find.txt`。
   - 再次输入 `3`，目录填 `demo_env`，关键词填 `*`，故意先填最小 `500`、最大 `100`（触发大小范围纠错），重输最大 `3000`、类型 `1`（精准筛出 2048 字节的 `demo_env/sub/data.bin`），导出选 `n`。
   - 在主菜单输入 `0` 退出程序；随后在命令行运行 `cat out_find.txt` 展示导出的归档文件内容，并运行 `./filebox ls demo_env -a` 展示命令行快捷模式。
2. **老师提问应答要点**：
   - **多层搜索怎么避免死循环？结果是怎么写入文件的？** `scan_tree` 函数遇到 `S_ISDIR` 子目录时递归调用自身，进入循环第一件事就是用 `strcmp` 过滤掉 `.`（自己）和 `..`（父目录），斩断循环引用；同时每次递归把子路径拼进独立的栈数组 `child[FB_MAX_PATH]`，防止下一次 `readdir` 覆盖数据。导出文件时用 `open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0644)` 创建文件，通过封装的 `write_all` 循环调用 `write` 系统调用写完所有字节后 `close`。

---

## 3. 个人实习报告（`班级_学号_学生姓名.docx`）分模块撰写指南

对照课程提供的《操作系统实习报告模板》7 个章节，第 1 节（项目功能）与第 2 节（团队分工）三人共用 [需求分析报告](../requirements.md) 第一、三、八章内容；**第 3～6 节每人重点围绕本人负责的 `.c` 文件展开**：

### 3.1 成员 A（`PWVolcano` — 重点写 `main_wc.c`）

- **第 3 节 设计过程与系统调用说明**：重点阐述双模式入口分发流程、`fgets` 行输入防呆机制，以及 `stat()`、`open()`、`read()`、`close()` 四个 Linux 系统调用的参数含义与 `4096` 字节缓冲区分块单遍扫描状态机（`in_word`、`line_has_char`、`line_has_visible` 三个状态标志的转换规则）。
- **第 4 节 关键代码说明**：贴出 `main_wc.c` 中的 `read_trimmed_line`（第 11～26 行）、`count_text_file` 核心 `while ((n = read(...)) > 0)` 循环（第 52～73 行）及 `main` 菜单分发循环（第 102～126 行），并按课程要求如实注明本人模块中 AI 工具生成代码及辅助报告撰写的比例。
- **第 5 节 调试过程（真实问题记录）**：
  1. **无尾随换行直达 `EOF` 误判为超长行**：初版仅凭 `strchr(buf, '\n') == NULL` 判定输入超长，在管道无换行输入（如 `printf '0' | ./filebox`）时误报超长/无效；后续在 PR #5 提交 `7a2055a` 中结合 `feof(stdin)` 与单字符前瞻区分真实截断与流结束，消除误报。
  2. **`open()` 失败原因细分**：初版对所有 `fd < 0` 统一报无权限读取；后续补充 `errno == EACCES` 判断，将权限拒绝与其他打开异常分开提示。
- **第 6 节 结果展示截图引用**：插入 `docs/verification/issue-4-screenshots/` 下的 **图 1（`01-build-and-menu.png`）**、**图 2（`02-member-a-wc-normal.png`）**、**图 3（`03-member-a-wc-errors.png`）**，在 Word 中为每张图添加“图 1 / 图 2 / 图 3”编号与图题说明。

### 3.2 成员 B（`Sek1ro-oka` — 重点写 `ls_mod.c`）

- **第 3 节 设计过程与系统调用说明**：重点阐述 Linux 目录文件组织结构，详解 `opendir()`、`readdir()`、`closedir()` 遍历 `struct dirent` 目录项的流程，以及通过 `stat()` 获取 `struct stat` 后对 `st_mode`（9 位 `S_IRUSR`～`S_IXOTH` 权限位掩码提取）、`st_size`（`< 1024 B` 与 `KB` 换算）和 `st_mtime`（`localtime` + `strftime` 时间格式化）的处理原理。
- **第 4 节 关键代码说明**：贴出 `ls_mod.c` 中的 `LsSummary` 结构体与 `format_mode` 权限位转换函数（第 16～26 行）、`print_entry`（第 45～67 行）及 `list_directory` 核心遍历过滤循环（第 86～113 行），并注明 AI 工具使用占比。
- **第 5 节 调试过程（真实问题记录）**：
  1. **`.` 与 `..` 特殊目录项导致子目录汇总多算 2 个**：Linux 每个目录默认包含 `.` 与 `..`，若不剔除会使 `dir_count` 虚增 2；通过在 `readdir` 循环首部判断 `strcmp(name, ".") == 0 || strcmp(name, "..") == 0` 跳过解决。
  2. **传入普通文件路径时的精确拦截**：在 `opendir` 前先用 `validate_target` 调用 `stat` 检查 `S_ISDIR(info.st_mode)`，对普通文件精准提示“是普通文件，请输入有效的文件夹路径”。
  3. **第 7 节改进设想素材**：C 标准库 `printf("%-24s")` 按 UTF-8 字节长度补齐空格，而 1 个汉字占 3 字节、终端显示占 2 列，后续可编写按东亚字符显示列宽补空格的辅助函数使中英文混排表头竖线严格对齐。
- **第 6 节 结果展示截图引用**：插入 **图 1（`01-build-and-menu.png`）**、**图 4（`04-member-b-ls-hidden.png`）**、**图 6（`06-e2e-errors-and-permissions.png`）** 并配齐图号与文字说明。

### 3.3 成员 C（`X-xu-X` — 重点写 `find_mod.c`）

- **第 3 节 设计过程与系统调用说明**：重点阐述深度优先（DFS）目录树递归搜索算法，说明 `opendir()` / `readdir()` / `closedir()` / `stat()` 在跨层遍历中的配合方式、无权限子目录 `EACCES` 容错跳过策略，以及结果归档阶段 `open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0644)`、`write()`（含处理短写的 `write_all` 循环）、`close()` 的持久化落盘流程。
- **第 4 节 关键代码说明**：贴出 `find_mod.c` 中的 `FindContext` 上下文结构体（第 24～33 行）、`entry_matches` 三条件匹配函数（第 80～90 行）、`scan_tree` 递归函数（第 104～128 行）与 `export_result` 导出函数（第 151～189 行），并注明 AI 工具使用占比。
- **第 5 节 调试过程（真实问题记录）**：
  1. **动态数组 `realloc` 扩容区初始化**：`FindContext.hits` 使用 `realloc` 按倍扩容存储命中字符串指针，`realloc` 新增内存区未自动清零，通过 `memset(grown + old, 0, ...)` 显式置空防止导出阶段越界访问。
  2. **目录自身的 `st_size` 干扰文件大小区间筛选**：Linux 目录的 `st_size`（通常为 `4096` 字节）代表目录元数据块大小而非文件夹内容体积，因此在 `entry_matches` 中限定字节区间条件仅对 `S_ISREG` 普通文件生效。
  3. **递归路径缓冲区隔离**：每次进入子目录前将拼接后的路径存入当前栈帧独立的 `char child[FB_MAX_PATH]`，避免跨层共享缓冲区导致路径串改。
- **第 6 节 结果展示截图引用**：插入 **图 1（`01-build-and-menu.png`）**、**图 5（`05-member-c-find-export.png`）**、**图 6（`06-e2e-errors-and-permissions.png`）** 并配齐图号与文字说明。

---

## 4. 组长最终打包提交操作

三位成员各自完成 `班级_学号_学生姓名.docx` 后，将 3 份 Word 报告放入指定文件夹（例如 `/mnt/d/操作系统/reports`），由组长在 WSL 中运行一键打包脚本：

```bash
bash scripts/package_submission.sh /mnt/d/操作系统/reports
```

脚本自动验证 `filebox.h`、`main_wc.c`、`ls_mod.c`、`find_mod.c` 四份源程序零警告编译通过，过滤掉模板与需求文档，仅将 **四份源程序 + 三份个人实习报告** 打包生成项目根目录下的 `filebox-os实习材料.zip`，核对打印出的文件清单无误后发送至指导教师邮箱 `yhyang@zafu.edu.cn`。
