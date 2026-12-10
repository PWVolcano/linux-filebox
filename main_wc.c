#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "filebox.h"

/* 读取一行并去除首尾空白；EOF 返回 -1，超长行清空残留缓冲并返回 -2 */
static int read_trimmed_line(char *buf, size_t size) {
    if (fgets(buf, (int)size, stdin) == NULL) return -1;
    if (strchr(buf, '\n') == NULL) {
        int ch = feof(stdin) ? EOF : getchar();
        if (ch != '\n' && ch != EOF) {
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            return -2;
        }
    }
    char *s = buf;
    while (*s == ' ' || *s == '\t') s++;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || s[len - 1] == ' ' || s[len - 1] == '\t')) s[--len] = '\0';
    if (s != buf) memmove(buf, s, len + 1);
    return (int)len;
}

static void print_cli_usage(void) {
    printf("用法说明（Linux 多功能文件工具箱）:\n"
           "  ./filebox                                  进入中文数字交互主菜单\n"
           "  ./filebox wc <文件路径>                    统计文本行数、单词数与字节数\n"
           "  ./filebox ls <目录路径> [-a]               查看目录详情列表（-a 显示隐藏项）\n"
           "  ./filebox find <起始目录> <关键词|*> [导出] 多层目录搜索与结果保存\n");
}

static int count_text_file(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) {
        printf(errno == EACCES ? "错误：当前用户无权限读取 \"%s\"\n" : "错误：找不到指定的路径 \"%s\"，请检查拼写是否存在\n", path);
        return 1;
    }
    if (S_ISDIR(st.st_mode)) { printf("错误：\"%s\" 是一个文件夹，文本统计功能仅支持普通文件\n", path); return 1; }
    if (!S_ISREG(st.st_mode)) { printf("错误：\"%s\" 不是普通文本文件，无法执行统计\n", path); return 1; }

    int fd = open(path, O_RDONLY);
    if (fd < 0) { printf(errno == EACCES ? "错误：当前用户无权限读取 \"%s\"\n" : "错误：无法打开文件 \"%s\"\n", path); return 1; }

    char buf[FB_IO_BUF_SIZE];
    long total_lines = 0, valid_lines = 0, total_words = 0, total_bytes = 0;
    int in_word = 0, line_has_char = 0, line_has_visible = 0;
    ssize_t n = 0;

    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < n; i++) {
            unsigned char c = (unsigned char)buf[i];
            total_bytes++;
            if (c == '\n') {
                total_lines++;
                if (line_has_visible) valid_lines++;
                in_word = line_has_char = line_has_visible = 0;
            } else {
                line_has_char = 1;
                if (c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f') in_word = 0;
                else {
                    line_has_visible = 1;
                    if (!in_word) { total_words++; in_word = 1; }
                }
            }
        }
    }
    close(fd);
    if (n < 0) { printf("错误：读取文件 \"%s\" 时发生异常\n", path); return 1; }
    if (line_has_char) { total_lines++; if (line_has_visible) valid_lines++; }

    printf("---------------- 文本统计结果 ----------------\n"
           "目标文件      : %s\n"
           "总行数        : %ld 行\n"
           "非空有效行数  : %ld 行\n"
           "英文单词数    : %ld 个\n"
           "总字节数      : %ld 字节\n"
           "----------------------------------------------\n",
           path, total_lines, valid_lines, total_words, total_bytes);
    return 0;
}

int run_wc_menu(void) {
    char path[FB_MAX_PATH];
    printf("请输入待统计的文本文件路径: ");
    fflush(stdout);
    int len = read_trimmed_line(path, sizeof(path));
    if (len == -1) return 1;
    if (len == -2) { printf("错误：输入的路径过长\n"); return 1; }
    if (len == 0) { printf("错误：文件路径不能为空\n"); return 1; }
    return count_text_file(path);
}

int run_wc_cli(int argc, char *argv[]) {
    if (argc != 1) { printf("参数错误！正确格式: ./filebox wc <文件路径>\n"); print_cli_usage(); return 1; }
    return count_text_file(argv[0]);
}

int main(int argc, char *argv[]) {
    if (argc >= 2) {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) { print_cli_usage(); return 0; }
        if (strcmp(argv[1], "wc") == 0) return run_wc_cli(argc - 2, argv + 2);
        if (strcmp(argv[1], "ls") == 0) return run_ls_cli(argc - 2, argv + 2);
        if (strcmp(argv[1], "find") == 0) return run_find_cli(argc - 2, argv + 2);
        printf("错误：未知子命令 \"%s\"\n", argv[1]);
        print_cli_usage();
        return 1;
    }

    char line[64];
    while (1) {
        printf("\n========== Linux 多功能文件工具箱 ==========\n"
               "  [1] 文本文件统计 (类 wc)\n  [2] 目录详情查看 (类 ls)\n  [3] 多条件文件搜索 (类 find)\n  [0] 退出程序\n"
               "============================================\n请选择功能编号 (0-3): ");
        fflush(stdout);
        int len = read_trimmed_line(line, sizeof(line));
        if (len == -1 || (len == 1 && line[0] == '0')) { printf("已退出 Linux 多功能文件工具箱。\n"); return 0; }
        if (len == 1 && line[0] == '1') run_wc_menu();
        else if (len == 1 && line[0] == '2') run_ls_menu();
        else if (len == 1 && line[0] == '3') run_find_menu();
        else printf("输入无效，请输入 0～3 之间的整数编号\n");
    }
}
