/*
 * 使用固定返回值并记录调用的车次替身，只供 B、C 独立测试链接。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "mock_train.h"

#include <stdlib.h>

struct TrainStore {
    int placeholder;
};

MockTrain mock_train;

void mock_train_reset(void)
{
    mock_train = (MockTrain){0};
    mock_train.query_status = HSR_NOT_FOUND;
    mock_train.availability_status = HSR_NOT_FOUND;
    mock_train.reserve_status = HSR_INSUFFICIENT_SEATS;
    mock_train.restore_status = HSR_CONFLICT;
}

HsrStatus train_create(TrainStore **out)
{
    if (out == NULL) {
        return HSR_INVALID_ARGUMENT;
    }

    *out = NULL;
    TrainStore *instance = malloc(sizeof *instance);
    if (instance == NULL) {
        return HSR_NO_MEMORY;
    }

    instance->placeholder = 0;
    *out = instance;
    return HSR_OK;
}

void train_destroy(TrainStore *store)
{
    free(store);
}

HsrStatus train_load(TrainStore *store, const char *path)
{
    (void)store;
    (void)path;
    return mock_train.load_status;
}

HsrStatus train_query(const TrainStore *store, const char *origin,
                      const char *destination, int quantity, TrainResults *out)
{
    (void)store;
    (void)origin;
    (void)destination;
    (void)quantity;
    if (mock_train.query_status != HSR_OK) {
        return mock_train.query_status;
    }
    if (mock_train.match.trip.train_id[0] == '\0') {
        out->items = NULL;
        out->count = 0;
        return HSR_OK;
    }

    TrainMatch *match = malloc(sizeof *match);
    if (match == NULL) {
        return HSR_NO_MEMORY;
    }
    *match = mock_train.match;
    out->items = match;
    out->count = 1;
    return HSR_OK;
}

HsrStatus train_sort(TrainResults *results, TrainSortKey key)
{
    (void)results;
    (void)key;
    return mock_train.sort_status;
}

void train_results_free(TrainResults *results)
{
    if (results != NULL) {
        free(results->items);
        results->items = NULL;
        results->count = 0;
    }
}

HsrStatus train_availability(const TrainStore *store, const Trip *trip,
                             SeatAvailability *out)
{
    (void)store;
    ++mock_train.availability_calls;
    mock_train.last_availability_trip = *trip;
    if (mock_train.availability_status == HSR_OK) {
        *out = mock_train.seats;
    }
    return mock_train.availability_status;
}

HsrStatus train_reserve(TrainStore *store, const Trip *trip, int quantity)
{
    (void)store;
    size_t call = mock_train.reserve_calls++;
    mock_train.last_reserve_trip = *trip;
    mock_train.last_reserve_quantity = quantity;
    if (call < mock_train.reserve_script_count) {
        return mock_train.reserve_script[call];
    }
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
