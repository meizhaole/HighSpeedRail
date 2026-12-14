/*
 * 按脚本返回并记录调用的订单替身，只供 C 独立测试链接。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "mock_order.h"

#include <stdio.h>
#include <stdlib.h>

struct OrderStore {
    int placeholder;
};

MockOrder mock_order;

void mock_order_reset(void)
{
    mock_order = (MockOrder){0};
    mock_order.book_status = HSR_INSUFFICIENT_SEATS;
    mock_order.find_status = HSR_NOT_FOUND;
    mock_order.find_by_waitlist_status = HSR_NOT_FOUND;
    mock_order.refund_status = HSR_NOT_FOUND;
}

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

    instance->placeholder = 0;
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
    return mock_order.load_status;
}

HsrStatus order_replay_active(OrderStore *store, TrainStore *trains)
{
    (void)store;
    (void)trains;
    return mock_order.replay_status;
}

HsrStatus order_book(OrderStore *store, TrainStore *trains,
                     const TicketRequest *request, const char *source_waitlist_id,
                     const char *path, Order *out)
{
    (void)store;
    (void)trains;
    (void)path;
    size_t call = mock_order.book_calls++;
    mock_order.last_request = *request;
    snprintf(mock_order.last_source_waitlist_id, sizeof mock_order.last_source_waitlist_id,
             "%s", source_waitlist_id == NULL ? "" : source_waitlist_id);
    HsrStatus status = mock_order.book_status;
    if (call < mock_order.book_script_count) {
        status = mock_order.book_script[call];
    }
    if (status == HSR_OK) {
        *out = mock_order.result;
    }
    return status;
}

HsrStatus order_find(const OrderStore *store, const char *id, Order *out)
{
    (void)store;
    (void)id;
    if (mock_order.find_status == HSR_OK) {
        *out = mock_order.result;
    }
    return mock_order.find_status;
}

HsrStatus order_find_by_waitlist_id(const OrderStore *store, const char *waitlist_id,
                                    Order *out)
{
    (void)store;
    (void)waitlist_id;
    if (mock_order.find_by_waitlist_status == HSR_OK) {
        *out = mock_order.result;
    }
    return mock_order.find_by_waitlist_status;
}

HsrStatus order_find_by_phone(const OrderStore *store, const char *phone,
                              OrderResults *out)
{
    (void)store;
    (void)phone;
    if (mock_order.find_status == HSR_NOT_FOUND) {
        return HSR_OK;
    }
    if (mock_order.find_status != HSR_OK) {
        return mock_order.find_status;
    }

    Order *order = malloc(sizeof *order);
    if (order == NULL) {
        return HSR_NO_MEMORY;
    }
    *order = mock_order.result;
    out->items = order;
    out->count = 1;
    return HSR_OK;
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
    (void)path;
    ++mock_order.refund_calls;
    snprintf(mock_order.last_refund_id, sizeof mock_order.last_refund_id, "%s", id);
    if (mock_order.refund_status == HSR_OK) {
        *out = mock_order.result;
    }
    return mock_order.refund_status;
}
