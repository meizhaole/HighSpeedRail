/*
 * 正式程序入口和车次文件路径。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include <stdio.h>
#include <stdlib.h>

#include "ui.h"

int main(void)
{
    HsrStatus status = ui_run(stdin, stdout, "data/trains.txt");
    if (status != HSR_OK) {
        fprintf(stderr, "程序结束，状态码 %d。\n", (int)status);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
