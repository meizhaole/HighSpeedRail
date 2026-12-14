/*
 * 会话订单模块的空表清理和待实现接口。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "order.h"

void order_destroy(OrderStore *store)
{
    /* 接入链表节点后，在清零前逐个释放节点。 */
    if (store != NULL) {
        *store = (OrderStore){0};
    }
}

HsrStatus order_book(OrderStore *store, TrainStore *trains,
                     const TicketRequest *request, int *out_id)
{
    (void)store;
    (void)trains;
    (void)request;
    (void)out_id;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus order_find(const OrderStore *store, int id, Order *out)
{
    (void)store;
    (void)id;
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

HsrStatus order_refund(OrderStore *store, TrainStore *trains, int id)
{
    (void)store;
    (void)trains;
    (void)id;
    return HSR_NOT_IMPLEMENTED;
}
