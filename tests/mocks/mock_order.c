/*
 * 只供 C 独立测试链接的订单替身。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "mock_order.h"

MockOrder mock_order;

void mock_order_reset(void)
{
    mock_order = (MockOrder){0};
    mock_order.book_status = HSR_INSUFFICIENT_SEATS;
    mock_order.find_status = HSR_NOT_FOUND;
    mock_order.refund_status = HSR_NOT_FOUND;
}

void order_destroy(OrderStore *store)
{
    if (store != NULL) {
        *store = (OrderStore){0};
    }
}

HsrStatus order_book(OrderStore *store, TrainStore *trains,
                     const TicketRequest *request, int *out_id)
{
    (void)store;
    (void)trains;
    ++mock_order.book_calls;
    mock_order.last_request = *request;
    if (mock_order.book_calls == mock_order.fail_on_call) return mock_order.failure;
    if (mock_order.book_status == HSR_OK) {
        *out_id = mock_order.result.id;
    }
    return mock_order.book_status;
}

HsrStatus order_find(const OrderStore *store, int id, Order *out)
{
    (void)store;
    (void)id;
    if (mock_order.find_status == HSR_OK) {
        *out = mock_order.result;
    }
    return mock_order.find_status;
}

HsrStatus order_find_by_phone(const OrderStore *store, const char *phone,
                              OrderResults *out)
{
    (void)store;
    (void)phone;
    if (mock_order.find_status == HSR_NOT_FOUND) {
        out->count = 0;
        return HSR_OK;
    }
    if (mock_order.find_status == HSR_OK) {
        out->items[0] = mock_order.result;
        out->count = 1;
    }
    return mock_order.find_status;
}

HsrStatus order_refund(OrderStore *store, TrainStore *trains, int id)
{
    (void)store;
    (void)trains;
    ++mock_order.refund_calls;
    mock_order.last_refund_id = id;
    return mock_order.refund_status;
}
