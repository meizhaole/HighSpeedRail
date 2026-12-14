/*
 * 可运行的菜单骨架，业务菜单项明确显示未实现。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "ui.h"

#include <string.h>

HsrStatus ui_run(FILE *input, FILE *output, const char *train_path,
                 const char *order_path, const char *waitlist_path)
{
    if (input == NULL || output == NULL || train_path == NULL ||
        order_path == NULL || waitlist_path == NULL) {
        return HSR_INVALID_ARGUMENT;
    }

    fputs("高铁票务管理系统（开发框架）\n", output);
    for (;;) {
        char line[64];

        fputs("\n1 查询车次  2 订票  3 查询订单  4 退票\n"
              "5 登记候补  6 查询候补  7 取消候补  0 退出\n"
              "请选择：", output);
        if (fflush(output) == EOF) {
            return HSR_IO_ERROR;
        }
        if (fgets(line, sizeof line, input) == NULL) {
            return ferror(input) ? HSR_IO_ERROR : HSR_OK;
        }

        if (strchr(line, '\n') == NULL && !feof(input)) {
            int ch;
            do {
                ch = fgetc(input);
            } while (ch != '\n' && ch != EOF);
            if (ferror(input)) {
                return HSR_IO_ERROR;
            }
            fputs("输入过长，请重新选择。\n", output);
            continue;
        }

        size_t length = strlen(line);
        if (length > 0 && line[length - 1] == '\n') {
            line[--length] = '\0';
        }
        if (length > 0 && line[length - 1] == '\r') {
            line[length - 1] = '\0';
        }
        if (strcmp(line, "0") == 0) {
            fputs("已退出。\n", output);
            return fflush(output) == EOF ? HSR_IO_ERROR : HSR_OK;
        }
        if (line[0] >= '1' && line[0] <= '7' && line[1] == '\0') {
            fputs("该业务功能未实现。\n", output);
        } else {
            fputs("无效选项，请输入 0 至 7。\n", output);
        }
    }
}
