/*
 * 独立测试中不受 NDEBUG 影响的检查宏。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_TEST_SUPPORT_H
#define HSR_TEST_SUPPORT_H

#include <stdio.h>
#include <stdlib.h>

#define CHECK(expression)                                                        \
    do {                                                                         \
        if (!(expression)) {                                                     \
            fprintf(stderr, "%s:%d: 检查失败：%s\n", __FILE__, __LINE__, #expression); \
            exit(EXIT_FAILURE);                                                  \
        }                                                                        \
    } while (0)

#endif
