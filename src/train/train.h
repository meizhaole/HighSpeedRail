/*
 * 车次模块接口。TrainStore 内部节点只由车次模块管理。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_TRAIN_H
#define HSR_TRAIN_H

#include "common.h"

typedef struct TrainStore TrainStore;

HsrStatus train_create(TrainStore **out);
void train_destroy(TrainStore *store);

/* 成功时用文件中的初始容量替换当前车次表。 */
HsrStatus train_load(TrainStore *store, const char *path);
HsrStatus train_query(const TrainStore *store, const char *origin,
                      const char *destination, int quantity, TrainResults *out);
HsrStatus train_sort(TrainResults *results, TrainSortKey key);
void train_results_free(TrainResults *results);

HsrStatus train_availability(const TrainStore *store, const Trip *trip,
                             SeatAvailability *out);
HsrStatus train_reserve(TrainStore *store, const Trip *trip, int quantity);
HsrStatus train_restore(TrainStore *store, const Trip *trip, int quantity);

#endif
