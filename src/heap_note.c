/*
 * heap_note.c — 一道基于 UAF 的堆利用 CTF 赛题
 *
 * 环境: Ubuntu 20.04 x86_64 / glibc 2.31
 * 编译: gcc -O0 -g -no-pie -fno-stack-protector -Wall -o heap_note heap_note.c
 *
 * 功能: 简单的笔记管理程序（增 / 删 / 改 / 查）
 * 漏洞: delete_note() 中 free(ptr) 之后没有把 notes[idx].ptr 置 NULL，
 *       而 edit_note() / show_note() 仍然通过该指针读写，形成 Use-After-Free。
 *       配合 add_note() 中 "Index 已被占用" 的检查只看 ptr 是否为空，
 *       选手必须使用 UAF 而非重新 add 来利用已释放的 chunk。
 *
 * 提示: 该程序没有栈溢出、没有格式化字符串，唯一入口就是 UAF。
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_NOTES 16
#define MAX_SIZE  0x1000

typedef struct {
    size_t size;   /* 分配时的请求大小；delete 后保留，UAF 读写依赖它 */
    char  *ptr;    /* 用户区指针；delete 后不清零 —— UAF 根源 */
} Note;

static Note notes[MAX_NOTES];

/* ---------- 输入辅助 ---------- */
static size_t read_num(const char *prompt)
{
    char buf[32];
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, sizeof(buf), stdin) == NULL)
        return 0;
    return (size_t)strtoul(buf, NULL, 10);
}

static void read_content(char *dst, size_t max)
{
    size_t len;
    printf("Length: ");
    len = read_num("");
    if (len > max)
        len = max;
    printf("Content: ");
    fflush(stdout);
    if (len > 0)
        (void)read(STDIN_FILENO, dst, len);
}

/* ---------- 功能函数 ---------- */
static void add_note(void)
{
    int idx = (int)read_num("Index: ");
    size_t size;

    if (idx < 0 || idx >= MAX_NOTES) {
        puts("[-] Invalid index");
        return;
    }
    if (notes[idx].ptr != NULL) {
        puts("[-] Already used");
        return;
    }

    size = read_num("Size: ");
    if (size == 0 || size > MAX_SIZE) {
        puts("[-] Invalid size");
        return;
    }

    notes[idx].ptr = (char *)malloc(size);
    if (notes[idx].ptr == NULL) {
        puts("[-] malloc failed");
        return;
    }
    notes[idx].size = size;

    read_content(notes[idx].ptr, size);
    puts("[+] Done");
}

static void delete_note(void)
{
    int idx = (int)read_num("Index: ");

    if (idx < 0 || idx >= MAX_NOTES) {
        puts("[-] Invalid index");
        return;
    }
    if (notes[idx].ptr == NULL) {
        puts("[-] Not found");
        return;
    }

    free(notes[idx].ptr);
    /* ============================================================
     * BUG: 这里缺少 notes[idx].ptr = NULL;
     * 指针仍然指向已释放的 chunk，后续 edit/show 可继续访问 —— UAF
     * ============================================================ */
    puts("[+] Done");
}

static void edit_note(void)
{
    int idx = (int)read_num("Index: ");

    if (idx < 0 || idx >= MAX_NOTES) {
        puts("[-] Invalid index");
        return;
    }
    if (notes[idx].ptr == NULL) {
        puts("[-] Not found");
        return;
    }

    /* 对已释放的 chunk 写入 —— UAF write */
    read_content(notes[idx].ptr, notes[idx].size);
    puts("[+] Done");
}

static void show_note(void)
{
    int idx = (int)read_num("Index: ");

    if (idx < 0 || idx >= MAX_NOTES) {
        puts("[-] Invalid index");
        return;
    }
    if (notes[idx].ptr == NULL) {
        puts("[-] Not found");
        return;
    }

    /* 用 write 而非 puts：不受 '\0' 截断，便于泄露 libc 指针 */
    write(STDOUT_FILENO, notes[idx].ptr, notes[idx].size);
    putchar('\n');
}

static void menu(void)
{
    puts("\n===== Heap Note v1.0 =====");
    puts("1. Add note");
    puts("2. Delete note");
    puts("3. Edit note");
    puts("4. Show note");
    puts("5. Exit");
    printf("Choice: ");
    fflush(stdout);
}

int main(void)
{
    int choice;

    /* 关闭 stdio 缓冲，避免 fgets 与 read 混用时的预读问题 */
    setvbuf(stdin,  NULL, _IONBF, 0);
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    while (1) {
        menu();
        choice = (int)read_num("");
        switch (choice) {
        case 1: add_note();    break;
        case 2: delete_note(); break;
        case 3: edit_note();   break;
        case 4: show_note();   break;
        case 5: puts("Bye!");  return 0;
        default: puts("[-] Invalid choice"); break;
        }
    }
}
