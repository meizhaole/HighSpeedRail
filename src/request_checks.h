/* 仅供 网页适配层和候补模块使用，不改变团队的公共接口。 */
#ifndef HSR_REQUEST_CHECKS_H
#define HSR_REQUEST_CHECKS_H

#include <string.h>
#include "common.h"

static inline int valid_phone(const char *phone)
{
    if (phone == NULL) return 0;
    for (size_t i = 0; i < HSR_PHONE_SIZE - 1; ++i) {
        if (phone[i] < '0' || phone[i] > '9') return 0;
    }
    return phone[HSR_PHONE_SIZE - 1] == '\0';
}

static inline int valid_train_id(const char *id)
{
    for (size_t i = 0; i < HSR_TRAIN_ID_SIZE; ++i) {
        char c = id[i];
        if (c == '\0') return i > 0;
        if (!(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9')) return 0;
    }
    return 0;
}

/* 按字节限制站名长度。拒绝截断的 UTF-8、控制字符和数据文件分隔符。 */
static inline int valid_station(const char *name)
{
    const unsigned char *s = (const unsigned char *)name;
    if (s[0] == ' ') return 0;
    for (size_t i = 0; i < HSR_STATION_SIZE;) {
        unsigned char c = s[i++];
        if (c == 0) return i > 1 && s[i - 2] != ' ';
        if (c < 0x80) {
            if (c < 0x20 || c == 0x7f || strchr("|@;,", c)) return 0;
            continue;
        }
        if (c < 0xc2 || c > 0xf4) return 0;
        size_t extra = c < 0xe0 ? 1 : (c < 0xf0 ? 2 : 3);
        if (i + extra >= HSR_STATION_SIZE) return 0;
        if ((c == 0xe0 && s[i] < 0xa0) || (c == 0xed && s[i] >= 0xa0) ||
            (c == 0xf0 && s[i] < 0x90) || (c == 0xf4 && s[i] >= 0x90)) return 0;
        for (size_t j = 0; j < extra; ++j) {
            if ((s[i++] & 0xc0) != 0x80) return 0;
        }
    }
    return 0;
}

#endif
