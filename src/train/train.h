/*
 * 车次模块接口。车次节点只由车次模块管理。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_TRAIN_H
#define HSR_TRAIN_H

#include "common.h"

typedef struct {
    struct TrainNode *head;
} TrainStore;

/* 调用者先用 {0} 初始化空表，加载失败时仍为空表。 */
HsrStatus train_load(TrainStore *store, const char *path);
void train_destroy(TrainStore *store);

HsrStatus train_query(const TrainStore *store, const char *origin,
                      const char *destination, int quantity, TrainResults *out);
HsrStatus train_sort(TrainResults *results, TrainSortKey key);

HsrStatus train_availability(const TrainStore *store, const Trip *trip,
                             SeatAvailability *out);
HsrStatus train_reserve(TrainStore *store, const Trip *trip, int quantity);
HsrStatus train_restore(TrainStore *store, const Trip *trip, int quantity);

#endif
