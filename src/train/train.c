/*
 * 车次模块的空容器和待实现接口。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "train.h"

#include <stdlib.h>

struct TrainStore {
    struct TrainNode *head;
};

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

    instance->head = NULL;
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
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus train_query(const TrainStore *store, const char *origin,
                      const char *destination, int quantity, TrainResults *out)
{
    (void)store;
    (void)origin;
    (void)destination;
    (void)quantity;
    (void)out;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus train_sort(TrainResults *results, TrainSortKey key)
{
    (void)results;
    (void)key;
    return HSR_NOT_IMPLEMENTED;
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
    (void)trip;
    (void)out;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus train_reserve(TrainStore *store, const Trip *trip, int quantity)
{
    (void)store;
    (void)trip;
    (void)quantity;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus train_restore(TrainStore *store, const Trip *trip, int quantity)
{
    (void)store;
    (void)trip;
    (void)quantity;
    return HSR_NOT_IMPLEMENTED;
}
