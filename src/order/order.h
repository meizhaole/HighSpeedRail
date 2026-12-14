/*
 * 订单模块接口。持久化事务和订单链表由订单模块管理。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_ORDER_H
#define HSR_ORDER_H

#include "train.h"

typedef struct OrderStore OrderStore;

HsrStatus order_create(OrderStore **out);
void order_destroy(OrderStore *store);

/* 先读取订单，再用已加载初始容量的车次表回放一次。 */
HsrStatus order_load(OrderStore *store, const char *path);
HsrStatus order_replay_active(OrderStore *store, TrainStore *trains);

/* 普通购票传 NULL。候补来源号用于安全重试。 */
HsrStatus order_book(OrderStore *store, TrainStore *trains,
                     const TicketRequest *request, const char *source_waitlist_id,
                     const char *path, Order *out);
HsrStatus order_find(const OrderStore *store, const char *id, Order *out);
HsrStatus order_find_by_waitlist_id(const OrderStore *store, const char *waitlist_id,
                                    Order *out);
HsrStatus order_find_by_phone(const OrderStore *store, const char *phone,
                              OrderResults *out);
void order_results_free(OrderResults *results);
HsrStatus order_refund(OrderStore *store, TrainStore *trains,
                       const char *id, const char *path, Order *out);

#endif
