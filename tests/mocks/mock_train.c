/*
 * 只供 B、C 独立测试链接的车次替身。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "mock_train.h"

MockTrain mock_train;

void mock_train_reset(void)
{
    mock_train = (MockTrain){0};
    mock_train.availability_status = HSR_NOT_FOUND;
    mock_train.reserve_status = HSR_INSUFFICIENT_SEATS;
    mock_train.restore_status = HSR_CONFLICT;
}

HsrStatus train_load(TrainStore *store, const char *path)
{
    (void)store;
    (void)path;
    return mock_train.load_status;
}

void train_destroy(TrainStore *store)
{
    if (store != NULL) {
        *store = (TrainStore){0};
    }
}

HsrStatus train_query(const TrainStore *store, const char *origin,
                      const char *destination, int quantity, TrainResults *out)
{
    (void)store;
    (void)origin;
    (void)destination;
    (void)quantity;
    if (mock_train.query_status == HSR_OK) {
        out->count = 0;
        if (mock_train.match.train_id[0] != '\0') {
            out->items[0] = mock_train.match;
            out->count = 1;
        }
    }
    return mock_train.query_status;
}

HsrStatus train_sort(TrainResults *results, TrainSortKey key)
{
    (void)results;
    (void)key;
    return HSR_OK;
}

HsrStatus train_availability(const TrainStore *store, const Trip *trip,
                             SeatAvailability *out)
{
    (void)store;
    (void)trip;
    ++mock_train.availability_calls;
    if (mock_train.availability_status == HSR_OK) {
        *out = mock_train.seats;
    }
    return mock_train.availability_status;
}

HsrStatus train_reserve(TrainStore *store, const Trip *trip, int quantity)
{
    (void)store;
    ++mock_train.reserve_calls;
    mock_train.last_reserve_trip = *trip;
    mock_train.last_reserve_quantity = quantity;
    return mock_train.reserve_status;
}

HsrStatus train_restore(TrainStore *store, const Trip *trip, int quantity)
{
    (void)store;
    ++mock_train.restore_calls;
    mock_train.last_restore_trip = *trip;
    mock_train.last_restore_quantity = quantity;
    return mock_train.restore_status;
}
