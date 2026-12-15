/*
 * B 的独立骨架测试，检查订单占位和车次替身。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include <string.h>

#include "mock_train.h"
#include "order.h"
#include "test_support.h"

int main(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = {{"G6154", "广州南", "郴州西"}, "13800000000", 2};
    Order result = {0};
    OrderResults results = {0};
    int id = 0;

    mock_train_reset();
    CHECK(order_book(&orders, &trains, &request, &id) == HSR_NOT_IMPLEMENTED);
    CHECK(order_find(&orders, 1, &result) == HSR_NOT_IMPLEMENTED);
    CHECK(order_find_by_phone(&orders, request.phone, &results) == HSR_NOT_IMPLEMENTED);
    CHECK(order_refund(&orders, &trains, 1) == HSR_NOT_IMPLEMENTED);
    CHECK(id == 0 && orders.head == NULL && orders.last_id == 0);
    CHECK(mock_train.reserve_calls == 0 && mock_train.restore_calls == 0);

    mock_train.reserve_status = HSR_OK;
    CHECK(train_reserve(&trains, &request.trip, 2) == HSR_OK);
    CHECK(mock_train.reserve_calls == 1 && mock_train.last_reserve_quantity == 2);
    CHECK(strcmp(mock_train.last_reserve_trip.train_id, "G6154") == 0);
    CHECK(train_restore(&trains, &request.trip, 1) == HSR_CONFLICT);
    CHECK(mock_train.restore_calls == 1 && mock_train.last_restore_quantity == 1);

    order_destroy(&orders);
    train_destroy(&trains);
    return EXIT_SUCCESS;
}
