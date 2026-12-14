/*
 * 终端程序的入口接口。调用者持有输入输出流，菜单负责模块编排。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_UI_H
#define HSR_UI_H

#include <stdio.h>

#include "common.h"

HsrStatus ui_run(FILE *input, FILE *output, const char *train_path,
                 const char *order_path, const char *waitlist_path);

#endif
