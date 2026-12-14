/*
 * 会话候补模块的空队列清理和待实现接口。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "waitlist.h"

void waitlist_destroy(WaitlistQueue *queue)
{
    /* 接入链表节点后，在清零前逐个释放节点。 */
    if (queue != NULL) {
        *queue = (WaitlistQueue){0};
    }
}

HsrStatus waitlist_add(WaitlistQueue *queue, const TrainStore *trains,
                       const TicketRequest *request, int *out_id)
{
    (void)queue;
    (void)trains;
    (void)request;
    (void)out_id;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus waitlist_find_by_phone(const WaitlistQueue *queue, const char *phone,
                                 WaitlistResults *out)
{
    (void)queue;
    (void)phone;
    (void)out;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus waitlist_cancel(WaitlistQueue *queue, int id)
{
    (void)queue;
    (void)id;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus waitlist_process(WaitlistQueue *queue, TrainStore *trains,
                           OrderStore *orders, size_t *processed)
{
    (void)queue;
    (void)trains;
    (void)orders;
    if (processed != NULL) {
        *processed = 0;
    }
    return HSR_NOT_IMPLEMENTED;
}
