/*
 * 终端程序入口。输入输出流和车次文件路径由调用者持有。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_UI_H
#define HSR_UI_H

#include <stdio.h>

#include "common.h"

HsrStatus ui_run(FILE *input, FILE *output, const char *train_path);

#endif
