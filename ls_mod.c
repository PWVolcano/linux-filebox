#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>

#include "filebox.h"

/* 模块 2：目录详情列表查看（类 ls）
 * 系统调用：stat 校验目标/提取元数据，opendir + readdir + closedir 遍历目录项，
 * localtime + strftime 格式化修改时间。始终排除 . 与 ..，隐藏项由开关控制。 */

typedef struct { int file_count; int dir_count; long long file_bytes; } LsSummary;

/* 生成 10 位类型与权限串：第 1 位 d/-/?，后 9 位按 rwx 三组展开 */
static void format_mode(mode_t mode, char out[11]) {
    static const mode_t bits[9] = {S_IRUSR, S_IWUSR, S_IXUSR, S_IRGRP,
                                   S_IWGRP, S_IXGRP, S_IROTH, S_IWOTH, S_IXOTH};
    int i;
    out[0] = S_ISDIR(mode) ? 'd' : (S_ISREG(mode) ? '-' : '?');
    for (i = 0; i < 9; i++) out[i + 1] = (mode & bits[i]) ? "rwx"[i % 3] : '-';
    out[10] = '\0';
}

/* 小于 1024 字节仅显示 B，否则附带保留 1 位小数的 KB 换算 */
static void format_size(long long bytes, char *buf, size_t size) {
    if (bytes < 1024) snprintf(buf, size, "%lld B", bytes);
    else snprintf(buf, size, "%lld B (%.1f KB)", bytes, (double)bytes / 1024.0);
}

/* 将 st_mtime 格式化为 YYYY-MM-DD HH:MM */
static void format_mtime(time_t mtime, char *buf, size_t size) {
    struct tm *t = localtime(&mtime);
    if (t == NULL) {
        snprintf(buf, size, "未知时间");
        return;
    }
    strftime(buf, size, "%Y-%m-%d %H:%M", t);
}

/* 打印单个目录项，并按类型累计汇总数据 */
static void print_entry(const char *dir_path, const char *name, LsSummary *summary) {
    char full_path[FB_MAX_PATH], mode_str[11], size_str[64], time_str[32];
    struct stat info;
    int written = snprintf(full_path, sizeof full_path, "%s/%s", dir_path, name);
    if (written < 0 || (size_t)written >= sizeof full_path) {
        printf("[跳过] 路径过长：%s\n", name);
        return;
    }
    if (stat(full_path, &info) != 0) {
        printf("[跳过] 无法获取属性：%s\n", name);
        return;
    }
    format_mode(info.st_mode, mode_str);
    format_size((long long)info.st_size, size_str, sizeof size_str);
    format_mtime(info.st_mtime, time_str, sizeof time_str);
    printf("%s | %-24s | %-16s | %s\n", mode_str, size_str, time_str, name);
    if (S_ISREG(info.st_mode)) {
        summary->file_count += 1;
        summary->file_bytes += (long long)info.st_size;
    } else if (S_ISDIR(info.st_mode)) {
        summary->dir_count += 1;
    }
}

/* 校验目标路径存在且为目录，失败时输出中文原因 */
static int validate_target(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0) {
        if (errno == EACCES) printf("错误：当前用户无权限读取 \"%s\"\n", path);
        else printf("错误：找不到指定的路径 \"%s\"，请检查拼写是否存在\n", path);
        return -1;
    }
    if (!S_ISDIR(info.st_mode)) {
        printf("错误：\"%s\" %s，请输入有效的文件夹路径\n", path,
               S_ISREG(info.st_mode) ? "是普通文件" : "不是文件夹");
        return -1;
    }
    return 0;
}

/* 核心目录列表：遍历、过滤、格式化输出并汇总 */
static int list_directory(const char *path, int show_hidden) {
    DIR *dir;
    struct dirent *entry;
    LsSummary summary = {0, 0, 0};
    int listed = 0;
    if (validate_target(path) != 0) return -1;
    dir = opendir(path);
    if (dir == NULL) {
        if (errno == EACCES) printf("错误：当前用户无权限读取 \"%s\"\n", path);
        else printf("错误：无法打开目录 \"%s\"（错误码 %d）\n", path, errno);
        return -1;
    }
    printf("目录：%s（隐藏文件：%s）\n", path, show_hidden ? "显示" : "不显示");
    printf("%-10s | %-24s | %-16s | %s\n", "权限与类型", "大小", "最后修改时间", "名称");
    printf("----------+------------------------+----------------+---------------------\n");
    while ((entry = readdir(dir)) != NULL) {
        const char *name = entry->d_name;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
        if (!show_hidden && name[0] == '.') continue;
        print_entry(path, name, &summary);
        listed += 1;
    }
    closedir(dir);
    if (listed == 0) printf("（当前目录下无可见条目）\n");
    printf("共列出：普通文件 %d 个，子目录 %d 个，文件合计大小 %lld 字节\n",
           summary.file_count, summary.dir_count, summary.file_bytes);
    return 0;
}

/* 读取一行输入并去掉行尾换行符，返回 -1 表示输入已结束 */
static int read_input_line(const char *prompt, char *buf, size_t size) {
    printf("%s", prompt);
    if (fgets(buf, (int)size, stdin) == NULL) return -1;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 0;
}

static void print_cli_usage(void) {
    printf("用法：./filebox ls <目录路径> [-a]\n"
           "  目录路径  待查看的文件夹路径，输入 . 表示当前目录\n"
           "  -a        显示以 . 开头的隐藏文件\n");
}

/* 菜单交互模式：输入路径与隐藏项开关后调用核心列表函数 */
int run_ls_menu(void) {
    char path[FB_MAX_PATH], choice[16];
    int show_hidden = 0;
    if (read_input_line("请输入待查看的目录路径（输入 . 表示当前目录，直接回车取消）: ",
                        path, sizeof path) != 0) {
        printf("\n错误：未能读取目录路径（输入已结束）\n");
        return 1;
    }
    if (path[0] == '\0') {
        printf("已取消本次目录查看。\n");
        return 0;
    }
    for (;;) {
        if (read_input_line("是否显示以 . 开头的隐藏文件？(y/n): ", choice, sizeof choice) != 0) {
            printf("\n错误：未能读取隐藏文件选项（输入已结束）\n");
            return 1;
        }
        if (choice[0] == 'y' || choice[0] == 'Y') { show_hidden = 1; break; }
        if (choice[0] == 'n' || choice[0] == 'N') { show_hidden = 0; break; }
        printf("输入无效，请输入 y（显示）或 n（不显示）。\n");
    }
    return list_directory(path, show_hidden) == 0 ? 0 : 1;
}

/* 命令行快捷模式：解析 <目录路径> [-a]，非法参数打印用法并返回非零 */
int run_ls_cli(int argc, char *argv[]) {
    int show_hidden = 0;
    if (argc < 1 || argv == NULL || argv[0] == NULL) {
        printf("错误：缺少待查看的目录路径\n");
        print_cli_usage();
        return 1;
    }
    if (argc > 1) {
        if (argc == 2 && strcmp(argv[1], "-a") == 0) {
            show_hidden = 1;
        } else {
            printf("错误：无法识别的附加选项 \"%s\"\n", argv[1]);
            print_cli_usage();
            return 1;
        }
    }
    return list_directory(argv[0], show_hidden) == 0 ? 0 : 1;
}
