/*
 * 车次替身的可配置返回值和调用记录。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_MOCK_TRAIN_H
#define HSR_MOCK_TRAIN_H

#include "train.h"

typedef struct {
    HsrStatus load_status;
    HsrStatus query_status;
    HsrStatus sort_status;
    HsrStatus availability_status;
    HsrStatus reserve_status;
    HsrStatus restore_status;
    const HsrStatus *reserve_script;
    size_t reserve_script_count;
    SeatAvailability seats;
    TrainMatch match;
    size_t availability_calls;
    size_t reserve_calls;
    size_t restore_calls;
    Trip last_availability_trip;
    Trip last_reserve_trip;
    Trip last_restore_trip;
    int last_reserve_quantity;
    int last_restore_quantity;
} MockTrain;

extern MockTrain mock_train;
void mock_train_reset(void);

#endif
