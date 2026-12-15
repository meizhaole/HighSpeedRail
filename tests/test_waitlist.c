/*
 * C 的独立骨架测试，检查候补占位、菜单入口和双替身。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "mock_order.h"
#include "mock_train.h"
#include "test_support.h"
#include "ui.h"
#include "waitlist.h"

int main(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    WaitlistQueue queue = {0};
    TicketRequest request = {{"G6154", "韶关", "郴州西"}, "13800000000", 2};
    SeatAvailability seats = {0};
    WaitlistResults results = {0};
    int id = 0;
    size_t processed = 10;

    mock_train_reset();
    mock_order_reset();
    CHECK(ui_run(NULL, stdout, "data/trains.txt") == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_add(&queue, &trains, &request, &id) == HSR_NOT_IMPLEMENTED);
    CHECK(waitlist_find_by_phone(&queue, request.phone, &results) == HSR_NOT_IMPLEMENTED);
    CHECK(waitlist_cancel(&queue, 1) == HSR_NOT_IMPLEMENTED);
    CHECK(waitlist_process(&queue, &trains, &orders, &processed) == HSR_NOT_IMPLEMENTED);
    CHECK(id == 0 && processed == 0);
    CHECK(queue.head == NULL && queue.tail == NULL && queue.count == 0);
    CHECK(mock_order.book_calls == 0);

    mock_train.availability_status = HSR_OK;
    mock_train.seats = (SeatAvailability){1, 2};
    CHECK(train_availability(&trains, &request.trip, &seats) == HSR_OK);
    CHECK(seats.remaining == 1 && seats.capacity == 2);

    CHECK(order_book(&orders, &trains, &request, &id) == HSR_INSUFFICIENT_SEATS);
    CHECK(id == 0);
    mock_order.book_status = HSR_OK;
    mock_order.result.id = 7;
    CHECK(order_book(&orders, &trains, &request, &id) == HSR_OK);
    CHECK(id == 7 && mock_order.book_calls == 2);
    CHECK(mock_order.last_request.quantity == 2);

    waitlist_destroy(&queue);
    order_destroy(&orders);
    train_destroy(&trains);
    return EXIT_SUCCESS;
}
