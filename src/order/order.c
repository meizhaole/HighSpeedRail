/*
 * 订单模块的空容器和待实现接口。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "order.h"

#include <stdlib.h>

struct OrderStore {
    struct OrderNode *head;
};

HsrStatus order_create(OrderStore **out)
{
    if (out == NULL) {
        return HSR_INVALID_ARGUMENT;
    }

    *out = NULL;
    OrderStore *instance = malloc(sizeof *instance);
    if (instance == NULL) {
        return HSR_NO_MEMORY;
    }

    instance->head = NULL;
    *out = instance;
    return HSR_OK;
}

void order_destroy(OrderStore *store)
{
    free(store);
}

HsrStatus order_load(OrderStore *store, const char *path)
{
    (void)store;
    (void)path;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus order_replay_active(OrderStore *store, TrainStore *trains)
{
    (void)store;
    (void)trains;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus order_book(OrderStore *store, TrainStore *trains,
                     const TicketRequest *request, const char *source_waitlist_id,
                     const char *path, Order *out)
{
    (void)store;
    (void)trains;
    (void)request;
    (void)source_waitlist_id;
    (void)path;
    (void)out;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus order_find(const OrderStore *store, const char *id, Order *out)
{
    (void)store;
    (void)id;
    (void)out;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus order_find_by_waitlist_id(const OrderStore *store, const char *waitlist_id,
                                    Order *out)
{
    (void)store;
    (void)waitlist_id;
    (void)out;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus order_find_by_phone(const OrderStore *store, const char *phone,
                              OrderResults *out)
{
    (void)store;
    (void)phone;
    (void)out;
    return HSR_NOT_IMPLEMENTED;
}

void order_results_free(OrderResults *results)
{
    if (results != NULL) {
        free(results->items);
        results->items = NULL;
        results->count = 0;
    }
}

HsrStatus order_refund(OrderStore *store, TrainStore *trains,
                       const char *id, const char *path, Order *out)
{
    (void)store;
    (void)trains;
    (void)id;
    (void)path;
    (void)out;
    return HSR_NOT_IMPLEMENTED;
}
