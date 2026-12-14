/*
 * 车次模块的空表清理和待实现接口。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "train.h"

HsrStatus train_load(TrainStore *store, const char *path)
{
    (void)store;
    (void)path;
    return HSR_NOT_IMPLEMENTED;
}

void train_destroy(TrainStore *store)
{
    /* 接入链表节点后，在清零前逐个释放节点。 */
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
    (void)out;
    return HSR_NOT_IMPLEMENTED;
}

HsrStatus train_sort(TrainResults *results, TrainSortKey key)
{
    (void)results;
    (void)key;
    return HSR_NOT_IMPLEMENTED;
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
