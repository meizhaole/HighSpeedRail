/*
 * 会话内订单模块接口。订单节点只由订单模块管理。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_ORDER_H
#define HSR_ORDER_H

#include "train.h"

typedef struct {
    struct OrderNode *head;
    int last_id;
} OrderStore;

/* 调用者用 {0} 初始化，销毁时只释放内部节点。 */
void order_destroy(OrderStore *store);

HsrStatus order_book(OrderStore *store, TrainStore *trains,
                     const TicketRequest *request, int *out_id);
HsrStatus order_find(const OrderStore *store, int id, Order *out);
HsrStatus order_find_by_phone(const OrderStore *store, const char *phone,
                              OrderResults *out);
HsrStatus order_refund(OrderStore *store, TrainStore *trains, int id);

#endif
