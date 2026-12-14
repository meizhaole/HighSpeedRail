/*
 * 会话内候补模块接口。候补节点只由候补模块管理。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_WAITLIST_H
#define HSR_WAITLIST_H

#include "order.h"

typedef struct {
    struct WaitlistNode *head;
    struct WaitlistNode *tail;
    size_t count;
    int last_id;
} WaitlistQueue;

/* 调用者用 {0} 初始化，销毁时只释放内部节点。 */
void waitlist_destroy(WaitlistQueue *queue);

HsrStatus waitlist_add(WaitlistQueue *queue, const TrainStore *trains,
                       const TicketRequest *request, int *out_id);
HsrStatus waitlist_find_by_phone(const WaitlistQueue *queue, const char *phone,
                                 WaitlistResults *out);
HsrStatus waitlist_cancel(WaitlistQueue *queue, int id);

/* processed 报告本轮已完成的转单数，出错时也保留这个计数。 */
HsrStatus waitlist_process(WaitlistQueue *queue, TrainStore *trains,
                           OrderStore *orders, size_t *processed);

#endif
