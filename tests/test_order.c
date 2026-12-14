/*
 * B 的独立测试入口，检查订单占位和车次替身的链接及调用。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include <string.h>

#include "mock_train.h"
#include "order.h"
#include "test_support.h"

int main(void)
{
    TrainStore *trains = NULL;
    OrderStore *orders = NULL;
    TicketRequest request = {{"HX101", "云桥", "星湾"}, "13800000000", 2};
    Order result = {0};
    OrderResults results = {0};
    const char *path = "orders-test.txt";

    mock_train_reset();
    CHECK(train_create(&trains) == HSR_OK);
    CHECK(order_create(&orders) == HSR_OK);
    CHECK(order_load(orders, path) == HSR_NOT_IMPLEMENTED);
    CHECK(order_replay_active(orders, trains) == HSR_NOT_IMPLEMENTED);
    CHECK(order_book(orders, trains, &request, NULL, path, &result) == HSR_NOT_IMPLEMENTED);
    CHECK(order_find(orders, "O0000000001", &result) == HSR_NOT_IMPLEMENTED);
    CHECK(order_find_by_waitlist_id(orders, "W0000000001", &result) == HSR_NOT_IMPLEMENTED);
    CHECK(order_find_by_phone(orders, request.phone, &results) == HSR_NOT_IMPLEMENTED);
    CHECK(order_refund(orders, trains, "O0000000001", path, &result) == HSR_NOT_IMPLEMENTED);
    CHECK(mock_train.reserve_calls == 0 && mock_train.restore_calls == 0);

    mock_train.reserve_status = HSR_OK;
    CHECK(train_reserve(trains, &request.trip, 2) == HSR_OK);
    CHECK(mock_train.reserve_calls == 1 && mock_train.last_reserve_quantity == 2);
    CHECK(strcmp(mock_train.last_reserve_trip.train_id, "HX101") == 0);
    CHECK(train_restore(trains, &request.trip, 1) == HSR_CONFLICT);
    CHECK(mock_train.restore_calls == 1 && mock_train.last_restore_quantity == 1);

    const HsrStatus replay_script[] = {HSR_OK, HSR_INSUFFICIENT_SEATS};
    mock_train_reset();
    mock_train.reserve_script = replay_script;
    mock_train.reserve_script_count = sizeof replay_script / sizeof replay_script[0];
    CHECK(train_reserve(trains, &request.trip, 2) == HSR_OK);
    CHECK(train_reserve(trains, &request.trip, 2) == HSR_INSUFFICIENT_SEATS);
    CHECK(mock_train.reserve_calls == 2);

    order_results_free(&results);
    order_destroy(orders);
    train_destroy(trains);
    return EXIT_SUCCESS;
}
