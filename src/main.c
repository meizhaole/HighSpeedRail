/*
 * 正式程序入口，准备运行文件并启动终端菜单。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "ui.h"

/* 正式文件优先；正式文件缺失时恢复上一次已提交的备份。 */
static HsrStatus prepare_runtime_file(const char *path, const char *backup,
                                      const char *header)
{
    FILE *file = fopen(path, "rb");
    if (file != NULL) {
        return fclose(file) == 0 ? HSR_OK : HSR_IO_ERROR;
    }
    if (errno != ENOENT) {
        return HSR_IO_ERROR;
    }

    file = fopen(backup, "rb");
    if (file != NULL) {
        if (fclose(file) != 0 || rename(backup, path) != 0) {
            return HSR_IO_ERROR;
        }
        return HSR_OK;
    }
    if (errno != ENOENT) {
        return HSR_IO_ERROR;
    }

    file = fopen(path, "wbx");
    if (file == NULL) {
        return HSR_IO_ERROR;
    }

    int written = fprintf(file, "%s\n", header);
    int closed = fclose(file);
    if (written < 0 || closed != 0) {
        remove(path);
        return HSR_IO_ERROR;
    }
    return HSR_OK;
}

int main(void)
{
    const char *train_path = "data/trains.txt";
    const char *order_path = "data/orders.txt";
    const char *waitlist_path = "data/waitlist.txt";

    if (prepare_runtime_file(order_path, "data/orders.txt.bak", HSR_ORDERS_HEADER) != HSR_OK ||
        prepare_runtime_file(waitlist_path, "data/waitlist.txt.bak", HSR_WAITLIST_HEADER "|0") != HSR_OK) {
        fputs("无法准备运行数据。请从项目根目录启动并检查 data 目录权限。\n", stderr);
        return EXIT_FAILURE;
    }

    HsrStatus status = ui_run(stdin, stdout, train_path, order_path, waitlist_path);
    if (status != HSR_OK) {
        fprintf(stderr, "程序结束，状态码 %d。\n", (int)status);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
