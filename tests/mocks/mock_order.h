/*
 * 订单替身的固定返回值和调用记录。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_MOCK_ORDER_H
#define HSR_MOCK_ORDER_H

#include "order.h"

typedef struct {
    HsrStatus book_status;
    HsrStatus find_status;
    HsrStatus refund_status;
    Order result;
    size_t book_calls;
    size_t refund_calls;
    TicketRequest last_request;
    int last_refund_id;
} MockOrder;

extern MockOrder mock_order;
void mock_order_reset(void);

#endif
