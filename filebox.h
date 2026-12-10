#ifndef FILEBOX_H
#define FILEBOX_H

/* 路径与读写缓冲区公共常量 */
#define FB_MAX_PATH 512
#define FB_IO_BUF_SIZE 4096

/* 模块 1 (main_wc.c - 成员 A / PWVolcano): 单文件文本统计 (类 wc) */
int run_wc_menu(void);
int run_wc_cli(int argc, char *argv[]);

/* 模块 2 (ls_mod.c - 成员 B / Sek1ro-oka): 目录详情列表查看 (类 ls) */
int run_ls_menu(void);
int run_ls_cli(int argc, char *argv[]);

/* 模块 3 (find_mod.c - 成员 C / X-xu-X): 多层目录多条件搜索与导出 (类 find) */
int run_find_menu(void);
int run_find_cli(int argc, char *argv[]);

#endif /* FILEBOX_H */
