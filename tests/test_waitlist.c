/*
 * C 的独立测试入口，检查候补占位、菜单入口和双替身。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include <string.h>

#include "mock_order.h"
#include "mock_train.h"
#include "test_support.h"
#include "ui.h"
#include "waitlist.h"

int main(void)
{
    TrainStore *trains = NULL;
    OrderStore *orders = NULL;
    WaitlistQueue *queue = NULL;
    TicketRequest request = {{"HX101", "青岚", "星湾"}, "13800000000", 2};
    WaitlistEntry entry = {0};
    WaitlistResults results = {0};
    SeatAvailability seats = {0};
    Order order = {0};
    size_t processed = 10;
    const char *wait_path = "waitlist-test.txt";
    const char *order_path = "orders-test.txt";

    mock_train_reset();
    mock_order_reset();
    CHECK(train_create(&trains) == HSR_OK);
    CHECK(order_create(&orders) == HSR_OK);
    CHECK(waitlist_create(&queue) == HSR_OK);
    CHECK(ui_run(NULL, stdout, "data/trains.txt", order_path, wait_path) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_load(queue, wait_path) == HSR_NOT_IMPLEMENTED);
    CHECK(waitlist_add(queue, trains, &request, wait_path, &entry) == HSR_NOT_IMPLEMENTED);
    CHECK(waitlist_find_by_phone(queue, request.phone, &results) == HSR_NOT_IMPLEMENTED);
    CHECK(waitlist_cancel(queue, orders, "W0000000001", wait_path) == HSR_NOT_IMPLEMENTED);
    CHECK(waitlist_process(queue, trains, orders, wait_path, order_path, &processed) == HSR_NOT_IMPLEMENTED);
    CHECK(processed == 0 && mock_order.book_calls == 0);

    mock_train.availability_status = HSR_OK;
    mock_train.seats = (SeatAvailability){1, 2};
    CHECK(train_availability(trains, &request.trip, &seats) == HSR_OK);
    CHECK(seats.remaining == 1 && seats.capacity == 2);

    const HsrStatus script[] = {HSR_INSUFFICIENT_SEATS, HSR_OK};
    mock_order.book_script = script;
    mock_order.book_script_count = sizeof script / sizeof script[0];
    strcpy(mock_order.result.id, "O0000000007");
    CHECK(order_book(orders, trains, &request, "W0000000001", order_path, &order) == HSR_INSUFFICIENT_SEATS);
    CHECK(order_book(orders, trains, &request, "W0000000001", order_path, &order) == HSR_OK);
    CHECK(mock_order.book_calls == 2);
    CHECK(strcmp(order.id, "O0000000007") == 0);
    CHECK(strcmp(mock_order.last_source_waitlist_id, "W0000000001") == 0);

    waitlist_results_free(&results);
    waitlist_destroy(queue);
    order_destroy(orders);
    train_destroy(trains);
    return EXIT_SUCCESS;
}
