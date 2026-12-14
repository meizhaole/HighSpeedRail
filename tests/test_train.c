/*
 * A 的独立测试入口，目前验证空容器、接口占位与样例路径。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "test_support.h"
#include "train.h"

int main(void)
{
    TrainStore *trains = NULL;
    TrainResults results = {0};
    Trip trip = {"HX101", "云桥", "星湾"};
    SeatAvailability seats = {0};

    FILE *fixture = fopen("data/trains.txt", "rb");
    CHECK(fixture != NULL);
    CHECK(fclose(fixture) == 0);

    CHECK(train_create(NULL) == HSR_INVALID_ARGUMENT);
    CHECK(train_create(&trains) == HSR_OK);
    CHECK(trains != NULL);
    CHECK(train_load(trains, "data/trains.txt") == HSR_NOT_IMPLEMENTED);
    CHECK(train_query(trains, trip.origin, trip.destination, 2, &results) == HSR_NOT_IMPLEMENTED);
    CHECK(train_sort(&results, TRAIN_SORT_DURATION) == HSR_NOT_IMPLEMENTED);
    CHECK(train_availability(trains, &trip, &seats) == HSR_NOT_IMPLEMENTED);
    CHECK(train_reserve(trains, &trip, 2) == HSR_NOT_IMPLEMENTED);
    CHECK(train_restore(trains, &trip, 2) == HSR_NOT_IMPLEMENTED);
    train_results_free(&results);
    CHECK(results.items == NULL && results.count == 0);
    train_destroy(trains);
    return EXIT_SUCCESS;
}
