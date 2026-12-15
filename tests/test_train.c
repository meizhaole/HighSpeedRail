/*
 * A 的独立骨架测试，检查车次样例路径和占位接口。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "test_support.h"
#include "train.h"

int main(void)
{
    TrainStore trains = {0};
    TrainResults results = {0};
    Trip trip = {"G6154", "广州南", "郴州西"};
    SeatAvailability seats = {0};

    FILE *fixture = fopen("data/trains.txt", "rb");
    CHECK(fixture != NULL);
    CHECK(fclose(fixture) == 0);

    CHECK(trains.head == NULL);
    CHECK(train_load(&trains, "data/trains.txt") == HSR_NOT_IMPLEMENTED);
    CHECK(train_query(&trains, trip.origin, trip.destination, 2, &results) == HSR_NOT_IMPLEMENTED);
    CHECK(train_sort(&results, TRAIN_SORT_DURATION) == HSR_NOT_IMPLEMENTED);
    CHECK(train_availability(&trains, &trip, &seats) == HSR_NOT_IMPLEMENTED);
    CHECK(train_reserve(&trains, &trip, 2) == HSR_NOT_IMPLEMENTED);
    CHECK(train_restore(&trains, &trip, 2) == HSR_NOT_IMPLEMENTED);
    CHECK(results.count == 0);
    train_destroy(&trains);
    CHECK(trains.head == NULL);
    return EXIT_SUCCESS;
}
