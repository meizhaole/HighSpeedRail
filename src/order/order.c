/*
 * 会话内订单模块：订单单链表、订票、查单、按手机号查单和退票。
 * 节点只由本模块分配和释放，OrderStore 由调用者用 {0} 初始化。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "order.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* order.h 中的 struct OrderNode *head 只作前向声明，节点布局由本文件决定。 */
struct OrderNode {
    Order data;
    struct OrderNode *next;
};

/* ---------- 请求合法性校验（不改变公共接口，只在订票和查单时使用） ---------- */

/* 固定 11 位 ASCII 数字，且字符串在 HSR_PHONE_SIZE 字节内结束。 */
static int valid_phone(const char *phone)
{
    size_t i;

    if (phone == NULL) {
        return 0;
    }
    for (i = 0; i < HSR_PHONE_SIZE; ++i) {
        char c = phone[i];
        if (c == '\0') {
            return i == HSR_PHONE_SIZE - 1;
        }
        if (c < '0' || c > '9') {
            return 0;
        }
    }
    return 0;
}

/* 1–15 位 ASCII 大写字母或数字，区分大小写。 */
static int valid_train_id(const char *id)
{
    size_t i;

    if (id == NULL) {
        return 0;
    }
    for (i = 0; i < HSR_TRAIN_ID_SIZE; ++i) {
        char c = id[i];
        if (c == '\0') {
            return i > 0;
        }
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) {
            return 0;
        }
    }
    return 0;
}

/* 站名按字节匹配：1–63 字节，无控制字符、首尾空格和数据分隔符。 */
static int valid_station(const char *name)
{
    const unsigned char *s = (const unsigned char *)name;
    size_t len = 0;
    size_t i;

    if (name == NULL || s[0] == '\0' || s[0] == ' ') {
        return 0;
    }
    while (len < HSR_STATION_SIZE && s[len] != '\0') {
        ++len;
    }
    if (len == 0 || len >= HSR_STATION_SIZE || s[len - 1] == ' ') {
        return 0;
    }
    for (i = 0; i < len; ++i) {
        unsigned char c = s[i];
        if (c < 0x80) {
            if (c < 0x20 || c == 0x7f || strchr("|@;,", c) != NULL) {
                return 0;
            }
        } else {
            size_t extra;
            size_t j;
            if (c >= 0xc2 && c <= 0xdf) {
                extra = 1;
            } else if (c >= 0xe0 && c <= 0xef) {
                extra = 2;
            } else if (c >= 0xf0 && c <= 0xf4) {
                extra = 3;
            } else {
                return 0;
            }
            if (i + extra >= len) {
                return 0;   /* 截断的多字节序列 */
            }
            for (j = 0; j < extra; ++j) {
                if ((s[++i] & 0xc0) != 0x80) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int valid_request(const TicketRequest *request)
{
    if (request == NULL || !valid_phone(request->phone) ||
        !valid_train_id(request->trip.train_id) ||
        !valid_station(request->trip.origin) ||
        !valid_station(request->trip.destination)) {
        return 0;
    }
    if (strcmp(request->trip.origin, request->trip.destination) == 0) {
        return 0;
    }
    return request->quantity >= 1 && request->quantity <= HSR_MAX_SEATS_PER_SEGMENT;
}

/* ---------- 链表内部操作 ---------- */

static size_t order_count(const OrderStore *store)
{
    const struct OrderNode *p;
    size_t n = 0;

    for (p = store->head; p != NULL; p = p->next) {
        ++n;
    }
    return n;
}

/* 尾插：链表始终按订单号升序，查单时可直接顺序复制。 */
static void order_append(OrderStore *store, struct OrderNode *node)
{
    struct OrderNode **tail = &store->head;

    while (*tail != NULL) {
        tail = &(*tail)->next;
    }
    *tail = node;
}

/* 快照按订单号升序；正常链表已有序，这里仍显式排序以防容器被外部改动。 */
static void sort_by_id(Order *items, size_t count)
{
    size_t i;

    for (i = 1; i < count; ++i) {
        Order value = items[i];
        size_t j = i;
        while (j > 0 && items[j - 1].id > value.id) {
            items[j] = items[j - 1];
            --j;
        }
        items[j] = value;
    }
}

/* ---------- 公共接口 ---------- */

void order_destroy(OrderStore *store)
{
    if (store == NULL) {
        return;
    }
    while (store->head != NULL) {
        struct OrderNode *next = store->head->next;
        free(store->head);
        store->head = next;
    }
    *store = (OrderStore){0};
}

HsrStatus order_book(OrderStore *store, TrainStore *trains,
                     const TicketRequest *request, int *out_id)
{
    struct OrderNode *node;
    HsrStatus status;

    if (store == NULL || trains == NULL || out_id == NULL || !valid_request(request)) {
        return HSR_INVALID_ARGUMENT;
    }
    if (order_count(store) >= HSR_MAX_ORDERS || store->last_id == INT_MAX) {
        return HSR_LIMIT_REACHED;
    }

    /* 扣票之前完成分配：A 失败时不需要回滚链表，只释放这个临时节点。 */
    node = malloc(sizeof *node);
    if (node == NULL) {
        return HSR_NO_MEMORY;
    }
    node->data.id = 0;
    node->data.request = *request;
    node->data.refunded = 0;
    node->next = NULL;

    status = train_reserve(trains, &request->trip, request->quantity);
    if (status != HSR_OK) {
        free(node);
        return status;
    }

    node->data.id = store->last_id + 1;
    order_append(store, node);
    store->last_id = node->data.id;
    *out_id = node->data.id;
    return HSR_OK;
}

HsrStatus order_find(const OrderStore *store, int id, Order *out)
{
    const struct OrderNode *p;

    if (store == NULL || out == NULL || id <= 0) {
        return HSR_INVALID_ARGUMENT;
    }
    for (p = store->head; p != NULL; p = p->next) {
        if (p->data.id == id) {
            *out = p->data;
            return HSR_OK;
        }
    }
    return HSR_NOT_FOUND;   /* 失败时 out 保持原值 */
}

HsrStatus order_find_by_phone(const OrderStore *store, const char *phone,
                              OrderResults *out)
{
    const struct OrderNode *p;
    size_t count = 0;

    if (store == NULL || out == NULL || !valid_phone(phone)) {
        return HSR_INVALID_ARGUMENT;   /* 失败时 out 保持原值 */
    }
    for (p = store->head; p != NULL && count < HSR_MAX_ORDERS; p = p->next) {
        if (strcmp(p->data.request.phone, phone) == 0) {
            out->items[count++] = p->data;
        }
    }
    sort_by_id(out->items, count);
    out->count = count;
    return HSR_OK;
}

HsrStatus order_refund(OrderStore *store, TrainStore *trains, int id)
{
    struct OrderNode *p;
    HsrStatus status;

    if (store == NULL || trains == NULL || id <= 0) {
        return HSR_INVALID_ARGUMENT;
    }
    for (p = store->head; p != NULL; p = p->next) {
        if (p->data.id == id) {
            break;
        }
    }
    if (p == NULL) {
        return HSR_NOT_FOUND;
    }
    if (p->data.refunded) {
        return HSR_ALREADY_REFUNDED;
    }

    /* 席位恢复成功后才改状态：失败时订单仍有效，可再次尝试。 */
    status = train_restore(trains, &p->data.request.trip, p->data.request.quantity);
    if (status != HSR_OK) {
        return status;
    }
    p->data.refunded = 1;
    return HSR_OK;
}
