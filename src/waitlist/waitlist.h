/*
 * 候补模块接口。队列节点只由候补模块管理。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_WAITLIST_H
#define HSR_WAITLIST_H

#include "order.h"

typedef struct WaitlistQueue WaitlistQueue;

HsrStatus waitlist_create(WaitlistQueue **out);
void waitlist_destroy(WaitlistQueue *queue);

HsrStatus waitlist_load(WaitlistQueue *queue, const char *path);
HsrStatus waitlist_add(WaitlistQueue *queue, const TrainStore *trains,
                       const TicketRequest *request, const char *path,
                       WaitlistEntry *out);
HsrStatus waitlist_find_by_phone(const WaitlistQueue *queue, const char *phone,
                                 WaitlistResults *out);
void waitlist_results_free(WaitlistResults *results);
HsrStatus waitlist_cancel(WaitlistQueue *queue, const OrderStore *orders,
                          const char *id, const char *path);

/* processed 在返回错误时仍报告本轮已经提交的出队数。 */
HsrStatus waitlist_process(WaitlistQueue *queue, TrainStore *trains,
                           OrderStore *orders, const char *waitlist_path,
                           const char *order_path, size_t *processed);

#endif
