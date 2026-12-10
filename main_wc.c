#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include "filebox.h"

int run_wc_menu(void) {
    printf("[待实现] 模块 1 (Issue #1): 单文件文本统计菜单交互\n");
    return 0;
}

int run_wc_cli(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    printf("[待实现] 模块 1 (Issue #1): 单文件文本统计命令行模式\n");
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc >= 2) {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
            printf("用法:\n");
            printf("  ./filebox                              进入中文数字交互菜单\n");
            printf("  ./filebox wc <文件路径>                统计文本行数、单词数与字节数\n");
            printf("  ./filebox ls <目录路径> [-a]           查看目录详情列表\n");
            printf("  ./filebox find <目录> <关键词|*> [导出] 多层目录搜索与结果保存\n");
            return 0;
        }
        if (strcmp(argv[1], "wc") == 0) {
            return run_wc_cli(argc - 2, argv + 2);
        }
        if (strcmp(argv[1], "ls") == 0) {
            return run_ls_cli(argc - 2, argv + 2);
        }
        if (strcmp(argv[1], "find") == 0) {
            return run_find_cli(argc - 2, argv + 2);
        }
        printf("未知子命令: %s（运行 ./filebox --help 查看用法）\n", argv[1]);
        return 1;
    }

    printf("[待实现] 模块 1 (Issue #1): 中文数字交互主菜单\n");
    return 0;
}
