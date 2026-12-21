/* 本次运行内的全局 FIFO 候补队列。车次和正式订单分别由 A、B 维护。 */
#include "waitlist.h"
#include "../request_checks.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct WaitlistNode {
    WaitlistEntry entry;
    struct WaitlistNode *next;
};

/* prev == NULL 表示删除队首。取消和转单共用这里的头尾维护逻辑。 */
static void remove_node(WaitlistQueue *queue, struct WaitlistNode *prev,
                        struct WaitlistNode *node)
{
    if (prev == NULL) {
        queue->head = node->next;
    } else {
        prev->next = node->next;
    }
    if (node == queue->tail) queue->tail = prev;
    --queue->count;
    free(node);
}

void waitlist_destroy(WaitlistQueue *queue)
{
    if (queue == NULL) return;
    while (queue->head != NULL) remove_node(queue, NULL, queue->head);
    *queue = (WaitlistQueue){0};
}

HsrStatus waitlist_add(WaitlistQueue *queue, const TrainStore *trains,
                       const TicketRequest *request, int *out_id)
{
    if (!queue || !trains || !request || !out_id) return HSR_INVALID_ARGUMENT;
    const Trip *trip = &request->trip;
    if (!valid_phone(request->phone) || !valid_train_id(trip->train_id) ||
        !valid_station(trip->origin) || !valid_station(trip->destination) ||
        strcmp(trip->origin, trip->destination) == 0 || request->quantity < 1 ||
        request->quantity > HSR_MAX_SEATS_PER_SEGMENT) {
        return HSR_INVALID_ARGUMENT;
    }
    if (queue->count >= HSR_MAX_WAITLIST || queue->last_id == INT_MAX) {
        return HSR_LIMIT_REACHED;
    }

    SeatAvailability seats;
    HsrStatus status = train_availability(trains, trip, &seats);
    if (status != HSR_OK) return status;
    if (request->quantity > seats.capacity) return HSR_INVALID_ARGUMENT;
    if (request->quantity <= seats.remaining) return HSR_CONFLICT;

    struct WaitlistNode *node = malloc(sizeof *node);
    if (!node) return HSR_NO_MEMORY;
    node->entry.request = *request;
    node->entry.id = queue->last_id + 1;
    node->next = NULL;
    if (queue->tail) {
        queue->tail->next = node;
    } else {
        queue->head = node;
    }
    queue->tail = node;
    ++queue->count;
    queue->last_id = node->entry.id;
    *out_id = node->entry.id;
    return HSR_OK;
}

HsrStatus waitlist_find_by_phone(const WaitlistQueue *queue, const char *phone,
                                 WaitlistResults *out)
{
    if (!queue || !out || !valid_phone(phone)) return HSR_INVALID_ARGUMENT;
    out->count = 0;
    for (const struct WaitlistNode *p = queue->head; p; p = p->next) {
        if (strcmp(p->entry.request.phone, phone) == 0) {
            out->items[out->count++] = p->entry;
        }
    }
    return HSR_OK;
}

HsrStatus waitlist_cancel(WaitlistQueue *queue, int id)
{
    if (!queue || id <= 0) return HSR_INVALID_ARGUMENT;
    struct WaitlistNode *prev = NULL;
    for (struct WaitlistNode *p = queue->head; p; p = p->next) {
        if (p->entry.id == id) {
            remove_node(queue, prev, p);
            return HSR_OK;
        }
        prev = p;
    }
    return HSR_NOT_FOUND;
}

HsrStatus waitlist_process(WaitlistQueue *queue, TrainStore *trains,
                           OrderStore *orders, size_t *processed)
{
    if (!processed) return HSR_INVALID_ARGUMENT;
    *processed = 0;
    if (!queue || !trains || !orders) return HSR_INVALID_ARGUMENT;

    while (queue->head) {
        int order_id;
        const TicketRequest *request = &queue->head->entry.request;
        /* B 负责扣票及建单。只有两者都成功后才能摘掉队首。 */
        HsrStatus status = order_book(orders, trains, request, &order_id);
        if (status == HSR_INSUFFICIENT_SEATS) return HSR_OK;  /* 不跳队 */
        if (status != HSR_OK) return status;
        remove_node(queue, NULL, queue->head);
        ++*processed;
    }
    return HSR_OK;
}
