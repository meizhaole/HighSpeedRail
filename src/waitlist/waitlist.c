/*
 * 候补模块的空队列容器和待实现接口。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "waitlist.h"

#include <stdlib.h>

struct WaitlistQueue {
    struct WaitlistNode *head;
    struct WaitlistNode *tail;
};

HsrStatus waitlist_create(WaitlistQueue **out)
{
    if (out == NULL) {
        return HSR_INVALID_ARGUMENT;
    }

    *out = NULL;
    WaitlistQueue *instance = malloc(sizeof *instance);
    if (instance == NULL) {
        return HSR_NO_MEMORY;
    }

    instance->head = NULL;
    instance->tail = NULL;
    *out = instance;
    return HSR_OK;
}

void waitlist_destroy(WaitlistQueue *queue)
{
    free(queue);
}

HsrStatus waitlist_load(WaitlistQueue *queue, const char *path)
{
    (void)queue;
    (void)path;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus waitlist_add(WaitlistQueue *queue, const TrainStore *trains,
                       const TicketRequest *request, const char *path,
                       WaitlistEntry *out)
{
    (void)queue;
    (void)trains;
    (void)request;
    (void)path;
    (void)out;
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

void waitlist_results_free(WaitlistResults *results)
{
    if (results != NULL) {
        free(results->items);
        results->items = NULL;
        results->count = 0;
    }
}

HsrStatus waitlist_cancel(WaitlistQueue *queue, const OrderStore *orders,
                          const char *id, const char *path)
{
    (void)queue;
    (void)orders;
    (void)id;
    (void)path;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus waitlist_process(WaitlistQueue *queue, TrainStore *trains,
                           OrderStore *orders, const char *waitlist_path,
                           const char *order_path, size_t *processed)
{
    (void)queue;
    (void)trains;
    (void)orders;
    (void)waitlist_path;
    (void)order_path;
    if (processed != NULL) {
        *processed = 0;
    }
    return HSR_NOT_IMPLEMENTED;
}
