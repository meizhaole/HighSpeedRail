/* 仅链接到 demo_c，不参与正式程序。本替身模拟一个售票区间，另提供只读车次对比，用于独立操作真实 C 菜单。 */
#include "ui.h"
#include "order.h"
#include <string.h>

static const Trip route = {"G6154", "韶关", "郴州西"};
enum { CAPACITY = 32 };
static int remaining;
static Order tickets[HSR_MAX_ORDERS];

HsrStatus train_load(TrainStore *store, const char *path)
{
    (void)store;
    (void)path;
    remaining = CAPACITY;
    return HSR_OK;
}

void train_destroy(TrainStore *store) { *store = (TrainStore){0}; }
void order_destroy(OrderStore *store) { *store = (OrderStore){0}; }

static int same_route(const char *from, const char *to)
{
    return !strcmp(from, route.origin) && !strcmp(to, route.destination);
}

HsrStatus train_query(const TrainStore *store, const char *from, const char *to,
                      int qty, TrainResults *out)
{
    (void)store;
    out->count = 0;
    /* 只读比较样例，G6154 跨越演示区间，受该段实时库存限制。 */
    if (!strcmp(from, "广州南") && !strcmp(to, "长沙南")) {
        if (qty <= 36) out->items[out->count++] = (TrainMatch){"G9606", 863, 1023, 160, 36};
        if (qty <= 2 && qty <= remaining)
            out->items[out->count++] = (TrainMatch){"G6154", 995, 1153, 158, remaining < 2 ? remaining : 2};
    }
    if (same_route(from, to) && qty <= remaining) {
        out->items[out->count++] = (TrainMatch){"G6154", 17 * 60 + 25, 17 * 60 + 58, 33, remaining};
    }
    return HSR_OK;
}

HsrStatus train_sort(TrainResults *results, TrainSortKey key)
{
    if (results->count == 2 && key == TRAIN_SORT_DURATION) {
        TrainMatch first = results->items[0];
        results->items[0] = results->items[1];
        results->items[1] = first;
    }
    return HSR_OK;
}

HsrStatus train_availability(const TrainStore *store, const Trip *trip, SeatAvailability *out)
{
    (void)store;
    if (strcmp(trip->train_id, route.train_id) || !same_route(trip->origin, trip->destination)) {
        return HSR_NOT_FOUND;
    }
    *out = (SeatAvailability){remaining, CAPACITY};
    return HSR_OK;
}

HsrStatus order_book(OrderStore *store, TrainStore *trains, const TicketRequest *r, int *out_id)
{
    SeatAvailability seats;
    HsrStatus status = train_availability(trains, &r->trip, &seats);
    if (status != HSR_OK) return status;
    if (r->quantity < 1 || r->quantity > seats.capacity) return HSR_INVALID_ARGUMENT;
    if (store->last_id >= HSR_MAX_ORDERS) return HSR_LIMIT_REACHED;
    if (r->quantity > seats.remaining) return HSR_INSUFFICIENT_SEATS;
    remaining -= r->quantity;
    *out_id = ++store->last_id;
    tickets[*out_id - 1] = (Order){*out_id, *r, 0};
    return HSR_OK;
}

HsrStatus order_find(const OrderStore *store, int id, Order *out)
{
    if (id < 1 || id > store->last_id) return HSR_NOT_FOUND;
    *out = tickets[id - 1];
    return HSR_OK;
}

HsrStatus order_find_by_phone(const OrderStore *store, const char *phone, OrderResults *out)
{
    out->count = 0;
    for (int i = 0; i < store->last_id; ++i) {
        if (!strcmp(phone, tickets[i].request.phone)) out->items[out->count++] = tickets[i];
    }
    return HSR_OK;
}

HsrStatus order_refund(OrderStore *store, TrainStore *trains, int id)
{
    (void)trains;
    if (id < 1 || id > store->last_id) return HSR_NOT_FOUND;
    Order *ticket = &tickets[id - 1];
    if (ticket->refunded) return HSR_ALREADY_REFUNDED;
    ticket->refunded = 1;
    remaining += ticket->request.quantity;
    return HSR_OK;
}

int main(void)
{
    puts("【C 模块独立演示】车次和订单为模拟数据，候补与菜单使用正式 C 代码。");
    puts("只读对比：广州南 → 长沙南，查 2 张。售票仅支持 G6154  韶关 → 郴州西  17:25 至 17:58  初始 32 张。退出后重置。");
    return ui_run(stdin, stdout, "demo") == HSR_OK ? 0 : 1;
}
