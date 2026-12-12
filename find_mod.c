#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "filebox.h"

/* 模块 3：多层目录多条件递归搜索与结果导出（类 find）
 * 系统调用：stat 校验起始路径并提取条目元数据；opendir/readdir/closedir
 * 深度递归遍历整棵目录树；open(O_WRONLY|O_CREAT|O_TRUNC)+write+close
 * 将本次搜索条件、命中清单与汇总落盘为本地文本归档。
 * 递归前先把子路径拼接进独立缓冲区，不复用 readdir 返回的 dirent，
 * 避免下一次 readdir 覆盖缓冲区导致深层路径错乱。 */

#define FB_MAX_KEYWORD 128
#define FB_MIN_HITS 64

typedef struct {
    char keyword[FB_MAX_KEYWORD];
    long long min_size;   /* 最小字节数，>= 0 */
    long long max_size;   /* 最大字节数，-1 表示不限上限 */
    int type;             /* 0 全部 / 1 仅普通文件 / 2 仅文件夹 */
    int traversed;        /* 成功打开的目录个数（含起始目录） */
    int matched;          /* 命中条目个数 */
    int capacity;         /* hits 已分配容量 */
    char **hits;          /* 命中行清单，供导出阶段回放 */
} FindContext;

/* 读取一行并去掉行尾换行；返回长度，输入结束返回 -1 */
static int read_line(char *buf, size_t size) {
    size_t len;
    int ch;
    if (fgets(buf, (int)size, stdin) == NULL) return -1;
    len = strlen(buf);
    /* 末字符不是换行：说明这行比缓冲区长，把残留字符读掉，
     * 否则剩下的半截会被下一次输入当成新的一行读进来 */
    if (len > 0 && buf[len - 1] != '\n') {
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return (int)strlen(buf);
}

/* 严格解析十进制整数（允许前导负号）；成功返回 0 */
static int parse_ll(const char *text, long long *value) {
    char *end = NULL;
    long long parsed;
    errno = 0;
    parsed = strtoll(text, &end, 10);
    if (errno != 0 || end == text) return -1;
    while (*end == ' ' || *end == '\t') end++;
    if (*end != '\0') return -1;
    *value = parsed;
    return 0;
}

/* 命中清单装满时按倍扩容；扩容失败则只打印不再归档，不影响搜索结果 */
static void ensure_capacity(FindContext *ctx) {
    int old = ctx->capacity;
    int next;
    char **grown;
    if (ctx->matched < old) return;
    next = (old == 0) ? FB_MIN_HITS : old * 2;
    grown = realloc(ctx->hits, (size_t)next * sizeof *grown);
    if (grown == NULL) return;
    /* realloc 不保证新扩容区为零，必须显式置空，否则导出阶段会把未写入
     * 的槽位当成有效指针去 strlen，属于越界读取 */
    memset(grown + old, 0, (size_t)(next - old) * sizeof *grown);
    ctx->hits = grown;
    ctx->capacity = next;
}

/* 判定条目是否同时满足类型、关键词与大小区间三项条件 */
static int entry_matches(const char *name, const struct stat *info, const FindContext *ctx) {
    if (ctx->type == 1 && !S_ISREG(info->st_mode)) return 0;
    if (ctx->type == 2 && !S_ISDIR(info->st_mode)) return 0;
    if (strcmp(ctx->keyword, "*") != 0 && strstr(name, ctx->keyword) == NULL) return 0;
    /* 大小区间只对普通文件生效：目录的 st_size 是目录项本身的元数据大小，
     * 与“文件占用多少字节”不是同一含义，强行比较会得到反直觉结果 */
    if (!S_ISREG(info->st_mode)) return 1;
    if (info->st_size < ctx->min_size) return 0;
    if (ctx->max_size >= 0 && info->st_size > ctx->max_size) return 0;
    return 1;
}

/* 打印并暂存一条命中记录，供导出阶段按原样回放 */
static void record_hit(FindContext *ctx, const char *path, const struct stat *info) {
    char line[FB_MAX_PATH + 64];
    ensure_capacity(ctx);
    snprintf(line, sizeof line, "[%s] %s (%lld 字节)",
             S_ISDIR(info->st_mode) ? "目录" : "文件", path, (long long)info->st_size);
    printf("%s\n", line);
    if (ctx->matched < ctx->capacity) ctx->hits[ctx->matched] = strdup(line);
    ctx->matched++;
}

/* 深度优先递归扫描；无权限子目录打印跳过提示后继续其余分支 */
static void scan_tree(const char *dir_path, FindContext *ctx) {
    DIR *dir = opendir(dir_path);
    struct dirent *entry;
    if (dir == NULL) {
        if (errno == EACCES) printf("[跳过] 无权限访问目录：%s\n", dir_path);
        else printf("[跳过] 无法打开目录：%s（%s）\n", dir_path, strerror(errno));
        return;
    }
    ctx->traversed++;
    while ((entry = readdir(dir)) != NULL) {
        char child[FB_MAX_PATH];
        struct stat info;
        int written;
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        written = snprintf(child, sizeof child, "%s/%s", dir_path, entry->d_name);
        if (written < 0 || (size_t)written >= sizeof child) {
            printf("[跳过] 路径过长：%s\n", entry->d_name);
            continue;
        }
        if (stat(child, &info) != 0) continue;
        if (entry_matches(entry->d_name, &info, ctx)) record_hit(ctx, child, &info);
        if (S_ISDIR(info.st_mode)) scan_tree(child, ctx);
    }
    closedir(dir);
}

/* 完整写入缓冲区，处理 write 短写；成功返回 0 */
static int write_all(int fd, const char *data, size_t length) {
    size_t done = 0;
    while (done < length) {
        ssize_t n = write(fd, data + done, length - done);
        if (n <= 0) return -1;
        done += (size_t)n;
    }
    return 0;
}

/* 回显本次搜索条件 */
static void print_conditions(const FindContext *ctx, const char *dir_path) {
    char range[64];
    if (ctx->max_size < 0) snprintf(range, sizeof range, "%lld 字节 ~ 不限", ctx->min_size);
    else snprintf(range, sizeof range, "%lld ~ %lld 字节", ctx->min_size, ctx->max_size);
    printf("开始搜索：目录 %s，关键词 %s，大小 %s，类型 %s\n", dir_path, ctx->keyword, range,
           ctx->type == 1 ? "仅普通文件" : (ctx->type == 2 ? "仅文件夹" : "不限"));
}

/* 将搜索条件、命中清单与汇总写入目标文本文件 */
static int export_result(const char *out_path, const FindContext *ctx, const char *dir_path) {
    char header[512];
    char range[64];
    char footer[128];
    int fd;
    int i;
    int status = 0;
    if (ctx->max_size < 0) snprintf(range, sizeof range, "%lld 字节 ~ 不限", ctx->min_size);
    else snprintf(range, sizeof range, "%lld ~ %lld 字节", ctx->min_size, ctx->max_size);
    fd = open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        printf("导出失败：无法创建或写入文件 \"%s\"\n", out_path);
        return -1;
    }
    snprintf(header, sizeof header,
             "========== 多层目录搜索归档 ==========\n"
             "起始目录：%s\n搜索关键词：%s\n大小区间：%s\n条目类型：%s\n"
             "--------------------------------------\n",
             dir_path, ctx->keyword, range,
             ctx->type == 1 ? "仅普通文件" : (ctx->type == 2 ? "仅文件夹" : "不限"));
    status = write_all(fd, header, strlen(header));
    for (i = 0; status == 0 && i < ctx->matched && i < ctx->capacity; i++) {
        if (ctx->hits[i] == NULL) continue;
        status = write_all(fd, ctx->hits[i], strlen(ctx->hits[i]));
        if (status == 0) status = write_all(fd, "\n", 1);
    }
    if (status == 0) {
        snprintf(footer, sizeof footer, "扫描完成：共遍历目录 %d 个，找到匹配项 %d 个\n",
                 ctx->traversed, ctx->matched);
        status = write_all(fd, footer, strlen(footer));
    }
    if (close(fd) != 0) status = -1;
    if (status != 0) {
        printf("导出失败：无法创建或写入文件 \"%s\"\n", out_path);
        return -1;
    }
    printf("结果已成功保存至：%s\n", out_path);
    return 0;
}

/* 释放命中清单占用的堆内存 */
static void release_hits(FindContext *ctx) {
    int i;
    for (i = 0; i < ctx->matched && i < ctx->capacity; i++) free(ctx->hits[i]);
    free(ctx->hits);
    ctx->hits = NULL;
    ctx->capacity = 0;
}

/* 校验起始路径存在且为目录，失败时输出中文原因 */
static int validate_start_dir(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0) {
        if (errno == EACCES) printf("错误：当前用户无权限读取 \"%s\"\n", path);
        else printf("错误：找不到指定的路径 \"%s\"，请检查拼写是否存在\n", path);
        return -1;
    }
    if (!S_ISDIR(info.st_mode)) {
        if (S_ISREG(info.st_mode)) printf("错误：\"%s\" 是普通文件，请输入有效的文件夹路径\n", path);
        else printf("错误：\"%s\" 不是文件夹，请输入有效的文件夹路径\n", path);
        return -1;
    }
    return 0;
}

/* 菜单交互模式：逐项采集条件 → 校验 → 递归搜索 → 可选导出 */
int run_find_menu(void) {
    char dir[FB_MAX_PATH];
    char keyword[FB_MAX_KEYWORD];
    char text[64];
    char choice[16];
    char out_path[FB_MAX_PATH];
    FindContext ctx;
    long long value = 0;

    memset(&ctx, 0, sizeof ctx);
    ctx.max_size = -1;

    printf("请输入起始搜索目录（输入 . 表示当前目录）: ");
    if (read_line(dir, sizeof dir) < 0) { printf("错误：未能读取起始目录\n"); return 1; }
    if (dir[0] == '\0') { printf("错误：起始目录不能为空\n"); return 1; }

    printf("请输入文件名关键词（输入 * 表示不限名称）: ");
    if (read_line(keyword, sizeof keyword) < 0) { printf("错误：未能读取搜索关键词\n"); return 1; }
    if (keyword[0] == '\0') { printf("错误：搜索关键词不能为空，不限名称请填 *\n"); return 1; }
    snprintf(ctx.keyword, sizeof ctx.keyword, "%s", keyword);

    while (1) {
        printf("请输入最小字节数（>= 0，如 0）: ");
        if (read_line(text, sizeof text) < 0) { printf("错误：未能读取最小字节数\n"); return 1; }
        if (parse_ll(text, &value) == 0 && value >= 0) { ctx.min_size = value; break; }
        printf("大小范围无效：最小值须 >= 0，最大值须 >= 最小值（或填 -1 表示不限）\n");
    }
    while (1) {
        printf("请输入最大字节数（填 -1 表示不限上限）: ");
        if (read_line(text, sizeof text) < 0) { printf("错误：未能读取最大字节数\n"); return 1; }
        if (parse_ll(text, &value) == 0 && (value == -1 || value >= ctx.min_size)) {
            ctx.max_size = value;
            break;
        }
        printf("大小范围无效：最小值须 >= 0，最大值须 >= 最小值（或填 -1 表示不限）\n");
    }
    while (1) {
        printf("请输入条目类型（0 全部 / 1 仅普通文件 / 2 仅文件夹）: ");
        if (read_line(text, sizeof text) < 0) { printf("错误：未能读取条目类型\n"); return 1; }
        if (parse_ll(text, &value) == 0 && value >= 0 && value <= 2) {
            ctx.type = (int)value;
            break;
        }
        printf("输入无效，请输入 0、1 或 2\n");
    }

    if (validate_start_dir(dir) != 0) { release_hits(&ctx); return 1; }

    print_conditions(&ctx, dir);
    scan_tree(dir, &ctx);
    if (ctx.matched == 0) {
        printf("未找到符合条件的条目（共遍历目录 %d 个，匹配 0 个）\n", ctx.traversed);
        release_hits(&ctx);
        return 0;
    }
    printf("扫描完成：共遍历目录 %d 个，找到匹配项 %d 个\n", ctx.traversed, ctx.matched);

    while (1) {
        printf("是否将搜索结果导出为文本文件？(y/n): ");
        if (read_line(choice, sizeof choice) < 0) { release_hits(&ctx); return 1; }
        if (choice[0] == 'n' || choice[0] == 'N') break;
        if (choice[0] != 'y' && choice[0] != 'Y') {
            printf("输入无效，请输入 y（导出）或 n（跳过）\n");
            continue;
        }
        printf("请输入保存文件名（如 out_find.txt）: ");
        if (read_line(out_path, sizeof out_path) < 0) { release_hits(&ctx); return 1; }
        if (out_path[0] == '\0') { printf("错误：保存文件名不能为空\n"); continue; }
        export_result(out_path, &ctx, dir);
        break;
    }
    release_hits(&ctx);
    return 0;
}

/* 命令行模式：./filebox find <起始目录> <关键词|*> [导出文件路径] */
int run_find_cli(int argc, char *argv[]) {
    FindContext ctx;
    memset(&ctx, 0, sizeof ctx);
    ctx.max_size = -1;
    ctx.type = 0;

    if (argc < 2 || argv == NULL || argv[0] == NULL || argv[1] == NULL) {
        printf("错误：参数不足，正确格式为 ./filebox find <起始目录> <关键词|*> [导出文件路径]\n");
        return 1;
    }
    if (argc > 3) {
        printf("错误：参数过多，正确格式为 ./filebox find <起始目录> <关键词|*> [导出文件路径]\n");
        return 1;
    }
    snprintf(ctx.keyword, sizeof ctx.keyword, "%s", argv[1]);
    if (validate_start_dir(argv[0]) != 0) { release_hits(&ctx); return 1; }

    print_conditions(&ctx, argv[0]);
    scan_tree(argv[0], &ctx);
    if (ctx.matched == 0) {
        printf("未找到符合条件的条目（共遍历目录 %d 个，匹配 0 个）\n", ctx.traversed);
        release_hits(&ctx);
        return 0;
    }
    printf("扫描完成：共遍历目录 %d 个，找到匹配项 %d 个\n", ctx.traversed, ctx.matched);
    if (argc == 3 && argv[2] != NULL && argv[2][0] != '\0') {
        export_result(argv[2], &ctx, argv[0]);
    }
    release_hits(&ctx);
    return 0;
}
