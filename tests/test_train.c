/*
 * A 模块的车次加载、检索排序和分段库存回归测试。
 * Created on 2026-12-22
 * @author: https://github.com/meizhaole
 */
#include <string.h>

#include "test_support.h"
#include "train.h"

static const char *const fixture_path = "data/trains.txt";

static void test_query_and_sort(const TrainStore *trains)
{
    TrainResults results = {0};
    const char *const by_departure[] = {"G9606", "G6154", "G1116", "G6020"};
    const char *const by_duration[] = {"G6154", "G9606", "G6020", "G1116"};

    CHECK(train_query(trains, "广州南", "长沙南", 2, &results) == HSR_OK);
    CHECK(results.count == sizeof(by_departure) / sizeof(by_departure[0]));
    CHECK(train_sort(&results, TRAIN_SORT_DEPARTURE) == HSR_OK);
    CHECK(results.count == sizeof(by_departure) / sizeof(by_departure[0]));
    for (size_t i = 0; i < results.count; i++) {
        CHECK(strcmp(results.items[i].train_id, by_departure[i]) == 0);
    }

    CHECK(train_sort(&results, TRAIN_SORT_DURATION) == HSR_OK);
    CHECK(results.count == sizeof(by_duration) / sizeof(by_duration[0]));
    for (size_t i = 0; i < results.count; i++) {
        CHECK(strcmp(results.items[i].train_id, by_duration[i]) == 0);
    }
    CHECK(results.items[0].departure_minute == 16 * 60 + 35);
    CHECK(results.items[0].arrival_minute == 19 * 60 + 13);
    CHECK(results.items[0].duration_minutes == 158);
    CHECK(results.items[0].remaining == 2);

    CHECK(train_query(trains, "广州南", "长沙南", 3, &results) == HSR_OK);
    CHECK(results.count == 3);
    for (size_t i = 0; i < results.count; i++) {
        CHECK(strcmp(results.items[i].train_id, "G6154") != 0);
    }

    CHECK(train_query(trains, "长沙南", "广州南", 2, &results) == HSR_OK);
    CHECK(results.count == 1);
    CHECK(strcmp(results.items[0].train_id, "G6153") == 0);

    const Trip reverse = {"G6154", "郴州西", "韶关"};
    SeatAvailability seats = {0};
    CHECK(train_availability(trains, &reverse, &seats) == HSR_NOT_FOUND);
}

static void check_seats(const TrainStore *trains, const Trip *trip, int remaining, int capacity)
{
    SeatAvailability seats = {0};
    CHECK(train_availability(trains, trip, &seats) == HSR_OK);
    CHECK(seats.remaining == remaining);
    CHECK(seats.capacity == capacity);
}

static void test_segment_inventory(TrainStore *trains)
{
    const Trip trip = {"G6154", "广州南", "郴州西"};
    const Trip first = {"G6154", "广州南", "韶关"};
    const Trip second = {"G6154", "韶关", "郴州西"};
    const Trip third = {"G6154", "郴州西", "衡阳东"};
    const Trip fourth = {"G6154", "衡阳东", "长沙南"};
    const Trip longer_trip = {"G6154", "广州南", "衡阳东"};

    check_seats(trains, &trip, 32, 32);
    CHECK(train_reserve(trains, &trip, 32) == HSR_OK);
    check_seats(trains, &trip, 0, 32);
    check_seats(trains, &first, 14, 46);
    check_seats(trains, &second, 0, 32);
    check_seats(trains, &third, 28, 28);
    check_seats(trains, &fourth, 2, 2);

    CHECK(train_reserve(trains, &trip, 1) == HSR_INSUFFICIENT_SEATS);
    CHECK(train_restore(trains, &longer_trip, 1) == HSR_CONFLICT);
    check_seats(trains, &first, 14, 46);
    check_seats(trains, &second, 0, 32);
    check_seats(trains, &third, 28, 28);

    CHECK(train_restore(trains, &trip, 32) == HSR_OK);
    CHECK(train_restore(trains, &second, 1) == HSR_CONFLICT);
    check_seats(trains, &trip, 32, 32);
    check_seats(trains, &first, 46, 46);
    check_seats(trains, &second, 32, 32);
    check_seats(trains, &third, 28, 28);
    check_seats(trains, &fourth, 2, 2);
}

static void test_bad_file_cleanup(void)
{
    const char *path = "test_train_invalid_fixture.txt";
    TrainStore trains = {0};
    FILE *file = fopen(path, "wbx");
    CHECK(file != NULL);
    CHECK(fputs("TRAINS|1\n"
                "G100|广州南@08:00;长沙南@10:00|6\n"
                "G101|广州南@08:30;长沙南@10:30|6,7\n", file) >= 0);
    CHECK(fclose(file) == 0);

    HsrStatus status = train_load(&trains, path);
    CHECK(remove(path) == 0);
    CHECK(status == HSR_FILE_ERROR);
    CHECK(trains.head == NULL);

    CHECK(train_load(&trains, fixture_path) == HSR_OK);
    train_destroy(&trains);
    CHECK(trains.head == NULL);
}

int main(void)
{
    TrainStore trains = {0};
    CHECK(train_load(&trains, fixture_path) == HSR_OK);
    test_query_and_sort(&trains);
    test_segment_inventory(&trains);
    train_destroy(&trains);
    CHECK(trains.head == NULL);

    test_bad_file_cleanup();
    return EXIT_SUCCESS;
}
