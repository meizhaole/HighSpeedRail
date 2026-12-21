/* C 的独立测试：直接调用候补接口，使用可控的车次、订单替身。 */
#include "mock_order.h"
#include "mock_train.h"
#include "test_support.h"
#include "waitlist.h"

#include <limits.h>
#include <string.h>

static const TicketRequest sample = {{"G6154", "韶关", "郴州西"}, "13800000001", 2};
static TrainStore trains;
static OrderStore orders;

static void reset(void)
{
    mock_train_reset();
    mock_order_reset();
    mock_train.availability_status = HSR_OK;
    mock_train.seats = (SeatAvailability){0, 32};
}

static int add(WaitlistQueue *q, const char *mobile, int qty)
{
    TicketRequest r = sample;
    int id = -1;
    strcpy(r.phone, mobile);
    r.quantity = qty;
    CHECK(waitlist_add(q, &trains, &r, &id) == HSR_OK);
    return id;
}

static void test_links(void)
{
    reset();
    WaitlistQueue q = {0};
    WaitlistResults found;
    CHECK(add(&q, sample.phone, 2) == 1 && q.head == q.tail);
    CHECK(add(&q, "13800000002", 1) == 2);
    CHECK(add(&q, sample.phone, 3) == 3);
    CHECK(add(&q, sample.phone, 4) == 4);
    CHECK(waitlist_find_by_phone(&q, sample.phone, &found) == HSR_OK);
    CHECK(found.count == 3 && found.items[0].id == 1 && found.items[1].id == 3);
    CHECK(found.items[2].id == 4 && found.items[2].request.quantity == 4);
    CHECK(waitlist_cancel(&q, 2) == HSR_OK);   /* 中间 */
    CHECK(waitlist_cancel(&q, 2) == HSR_NOT_FOUND);
    CHECK(waitlist_cancel(&q, 4) == HSR_OK);   /* 队尾 */
    CHECK(add(&q, sample.phone, 5) == 5);
    CHECK(waitlist_cancel(&q, 1) == HSR_OK);   /* 队首 */
    CHECK(waitlist_find_by_phone(&q, sample.phone, &found) == HSR_OK);
    CHECK(found.count == 2 && found.items[0].id == 3 && found.items[1].id == 5);
    CHECK(waitlist_cancel(&q, 3) == HSR_OK && q.head == q.tail);
    CHECK(waitlist_cancel(&q, 5) == HSR_OK && !q.head && !q.tail && !q.count);
    CHECK(waitlist_find_by_phone(&q, sample.phone, &found) == HSR_OK && !found.count);
    CHECK(add(&q, sample.phone, 1) == 6 && q.count == 1);
    waitlist_destroy(&q);
    CHECK(!q.head && !q.tail && !q.count && !q.last_id);
    waitlist_destroy(&q);
    waitlist_destroy(NULL);
}

static void test_rejections(void)
{
    reset();
    WaitlistQueue q = {0};
    TicketRequest r = sample;
    WaitlistResults found;
    found.count = 9;
    int id = 77;
    size_t n = 8;
    CHECK(waitlist_add(NULL, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_add(&q, NULL, &r, &id) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_add(&q, &trains, NULL, &id) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_add(&q, &trains, &r, NULL) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_find_by_phone(&q, "123", &found) == HSR_INVALID_ARGUMENT && found.count == 9);
    CHECK(waitlist_find_by_phone(&q, NULL, &found) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_cancel(&q, 0) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_process(NULL, &trains, &orders, &n) == HSR_INVALID_ARGUMENT && n == 0);
    CHECK(waitlist_process(&q, &trains, &orders, NULL) == HSR_INVALID_ARGUMENT);
    r.phone[2] = 'x';
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r = sample;
    strcpy(r.trip.origin, r.trip.destination);
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r = sample;
    memset(r.trip.train_id, 'A', sizeof r.trip.train_id);
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r = sample;
    strcpy(r.trip.origin, "X\xe4\xb8");  /* 截断的 UTF-8 */
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r = sample;
    r.quantity = 0;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r.quantity = 10000;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    CHECK(!mock_train.availability_calls);
    r.quantity = 33;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r.quantity = 2;
    mock_train.seats.remaining = 2;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_CONFLICT);
    mock_train.availability_status = HSR_NOT_FOUND;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_NOT_FOUND);
    CHECK(id == 77 && !q.count && !q.last_id && !q.head && !q.tail);
    mock_train.availability_status = HSR_OK;
    mock_train.seats.remaining = 1;
    CHECK(add(&q, sample.phone, 2) == 1);
    waitlist_destroy(&q);
}

static void test_bounds(void)
{
    reset();
    WaitlistQueue q = {0};
    WaitlistResults list;
    int id = 88;
    for (int i = 1; i <= HSR_MAX_WAITLIST; ++i) CHECK(add(&q, sample.phone, 1) == i);
    CHECK(waitlist_add(&q, &trains, &sample, &id) == HSR_LIMIT_REACHED && id == 88);
    CHECK(waitlist_find_by_phone(&q, sample.phone, &list) == HSR_OK);
    CHECK(list.count == HSR_MAX_WAITLIST && list.items[list.count - 1].id == HSR_MAX_WAITLIST);
    CHECK(waitlist_cancel(&q, 1) == HSR_OK);
    CHECK(add(&q, sample.phone, 2) == HSR_MAX_WAITLIST + 1);
    waitlist_destroy(&q);
    q.last_id = INT_MAX - 1;
    CHECK(add(&q, sample.phone, 2) == INT_MAX);
    CHECK(waitlist_add(&q, &trains, &sample, &id) == HSR_LIMIT_REACHED && id == 88);
    waitlist_destroy(&q);
}

static void test_process(void)
{
    reset();
    WaitlistQueue q = {0};
    size_t n = 7;
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_OK && !n && !mock_order.book_calls);
    add(&q, sample.phone, 32);
    add(&q, "13800000002", 1);
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_OK && n == 0);
    CHECK(q.count == 2 && mock_order.book_calls == 1 && mock_order.last_request.quantity == 32);
    mock_order.book_status = HSR_NO_MEMORY;
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_NO_MEMORY && !n && q.count == 2);
    mock_order.book_status = HSR_OK;
    mock_order.fail_on_call = mock_order.book_calls + 2;
    mock_order.failure = HSR_LIMIT_REACHED;
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_LIMIT_REACHED);
    CHECK(n == 1 && q.count == 1 && q.head == q.tail && mock_order.last_request.quantity == 1);
    CHECK(add(&q, sample.phone, 3) == 3);
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_OK && n == 2);
    CHECK(!q.count && !q.head && !q.tail && mock_order.last_request.quantity == 3);
    CHECK(!mock_train.reserve_calls && !mock_train.restore_calls);
    waitlist_destroy(&q);
}

int main(void)
{
    test_links();
    test_rejections();
    test_bounds();
    test_process();
    return EXIT_SUCCESS;
}
