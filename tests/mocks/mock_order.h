/*
 * 订单替身的可配置返回值、订票脚本和调用记录。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_MOCK_ORDER_H
#define HSR_MOCK_ORDER_H

#include "order.h"

typedef struct {
    HsrStatus load_status;
    HsrStatus replay_status;
    HsrStatus book_status;
    HsrStatus find_status;
    HsrStatus find_by_waitlist_status;
    HsrStatus refund_status;
    const HsrStatus *book_script;
    size_t book_script_count;
    Order result;
    size_t book_calls;
    size_t refund_calls;
    TicketRequest last_request;
    char last_source_waitlist_id[HSR_ID_SIZE];
    char last_refund_id[HSR_ID_SIZE];
} MockOrder;

extern MockOrder mock_order;
void mock_order_reset(void);

#endif
