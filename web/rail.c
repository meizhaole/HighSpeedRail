/* 网页适配层，连接候补模块、示例库存和 JavaScript */
#include "waitlist.h"
#include "../src/request_checks.h"
#include "timetable.h"
#include <string.h>

#define WEB(name) __attribute__((export_name(#name)))
static TrainStore trains;
static OrderStore orders;
static WaitlistQueue queue;
static Order records[HSR_MAX_ORDERS];
static char phone[HSR_PHONE_SIZE];
static HsrStatus process_error;

typedef struct {Train *train; int from, to;} Range;

/* 校验车次索引和区间范围 */
static int valid_range(int t, int a, int b)
{
    return t >= 0 && t < (int)(sizeof routes / sizeof *routes) && a >= 0 && a < b && b < (int)routes[t].stop_count;
}

/* 根据请求定位车次及区间下标 */
static Range locate(const Trip *trip)
{
    for (size_t i = 0; i < sizeof routes / sizeof *routes; ++i) {
        Train *train = &routes[i];
        if (strcmp(train->id, trip->train_id) != 0) continue;
        int from = -1;
        for (int j = 0; j < (int)train->stop_count; ++j) {
            if (!strcmp(train->stops[j].name, trip->origin)) from = j;
            if (from >= 0 && j > from && !strcmp(train->stops[j].name, trip->destination))
                return (Range){train, from, j};
        }
    }
    return (Range){0};
}

/* 获取区间内的最小余票数 */
static int minimum(const int *seats, int a, int b)
{
    int n = seats[a];
    for (int j = a + 1; j < b; ++j) if (seats[j] < n) n = seats[j];
    return n;
}

/* 返回指定区间的余票数 */
WEB(remaining) int remaining(int t, int a, int b)
{
    return valid_range(t, a, b) ? minimum(routes[t].remaining_seats, a, b) : -1;
}

/* 查询指定行程区间的余票和容量 */
HsrStatus train_availability(const TrainStore *store, const Trip *trip, SeatAvailability *out)
{
    (void)store;
    Range r = locate(trip);
    if (!r.train) return HSR_NOT_FOUND;
    out->remaining = minimum(r.train->remaining_seats, r.from, r.to);
    out->capacity = minimum(r.train->initial_seats, r.from, r.to);
    return HSR_OK;
}

/* 为页面创建订单并扣减区间库存 */
HsrStatus order_book(OrderStore *store, TrainStore *tr, const TicketRequest *req, int *id)
{
    (void)tr;
    if (store->last_id >= HSR_MAX_ORDERS) return HSR_LIMIT_REACHED;
    Range r = locate(&req->trip);
    if (!r.train) return HSR_NOT_FOUND;
    if (req->quantity < 1 || req->quantity > minimum(r.train->initial_seats, r.from, r.to))
        return HSR_INVALID_ARGUMENT;
    if (req->quantity > minimum(r.train->remaining_seats, r.from, r.to))
        return HSR_INSUFFICIENT_SEATS;
    for (int i = r.from; i < r.to; ++i) r.train->remaining_seats[i] -= req->quantity;
    *id = ++store->last_id;
    records[*id - 1] = (Order){*id, *req, 0};
    return HSR_OK;
}

/* 退票并恢复对应区间库存 */
static HsrStatus refund(int id)
{
    if (id <= 0 || id > orders.last_id) return HSR_NOT_FOUND;
    Order *o = &records[id - 1];
    if (o->refunded) return HSR_ALREADY_REFUNDED;
    Range r = locate(&o->request.trip);
    if (!r.train) return HSR_NOT_FOUND;
    for (int i = r.from; i < r.to; ++i) r.train->remaining_seats[i] += o->request.quantity;
    o->refunded = 1;
    return HSR_OK;
}

/* 暴露手机号存储给 JavaScript */
WEB(phone_buffer) char *phone_buffer(void) {
    return phone;
}

/* 建立候补或订单，成功返回编号，失败返回负状态码 */
WEB(reserve) int reserve(int t, int a, int b, int qty, int wait)
{
    if (!valid_range(t, a, b) || !valid_phone(phone) || qty < 1 || qty > HSR_MAX_SEATS_PER_SEGMENT)
        return -HSR_INVALID_ARGUMENT;
    TicketRequest req = {0};
    strcpy(req.trip.train_id, routes[t].id);
    strcpy(req.trip.origin, routes[t].stops[a].name);
    strcpy(req.trip.destination, routes[t].stops[b].name);
    strcpy(req.phone, phone);
    req.quantity = qty;
    int id;
    HsrStatus status = wait ? waitlist_add(&queue, &trains, &req, &id) : order_book(&orders, &trains, &req, &id);
    return status == HSR_OK ? id : -(int)status;
}

/* 退票或取消候补后处理队列并返回转单数量 */
WEB(release) int release(int id, int cancel)
{
    HsrStatus status = cancel ? waitlist_cancel(&queue, id) : refund(id);
    if (status != HSR_OK) return -(int)status;
    size_t n = 0;
    process_error = waitlist_process(&queue, &trains, &orders, &n);
    return (int)n;
}

/* 获取候补处理的最后一次错误状态 */
WEB(last_error) int last_error(void) { return (int)process_error; }

/* 获取当前会话的最后一个订单号 */
WEB(last_order) int last_order(void) { return orders.last_id; }

/* 获取候补队列中的等待人数 */
WEB(pending) int pending(void) { return (int)queue.count; }
