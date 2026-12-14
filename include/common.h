/*
 * 高铁票务系统的公共常量、状态码和数据快照。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_COMMON_H
#define HSR_COMMON_H

#include <stddef.h>
#include <stdint.h>

enum {
    HSR_MAX_STOPS = 16,
    HSR_TRAIN_ID_SIZE = 16,
    HSR_STATION_SIZE = 64,
    HSR_PHONE_SIZE = 12,
    HSR_ID_SIZE = 12,
    HSR_ID_DIGITS = 10,
    HSR_MINUTES_PER_DAY = 1440,
    HSR_MAX_SEATS_PER_SEGMENT = 9999,
    HSR_TEXT_LINE_SIZE = 2048
};

#define HSR_MAX_SEQUENCE UINT64_C(9999999999)
#define HSR_ORDERS_HEADER "ORDERS|1"
#define HSR_WAITLIST_HEADER "WAITLIST|1"
#define HSR_TRAINS_HEADER "TRAINS|1"

typedef enum {
    HSR_OK = 0,
    HSR_NOT_IMPLEMENTED,
    HSR_INVALID_ARGUMENT,
    HSR_NOT_FOUND,
    HSR_INSUFFICIENT_SEATS,
    HSR_CONFLICT,
    HSR_ALREADY_REFUNDED,
    HSR_IO_ERROR,
    HSR_FORMAT_ERROR,
    HSR_NO_MEMORY,
    HSR_LIMIT_REACHED,
    HSR_STATE_ERROR
} HsrStatus;

typedef struct {
    char name[HSR_STATION_SIZE];
    int minute_of_day;
} Station;

typedef struct {
    char id[HSR_TRAIN_ID_SIZE];
    size_t stop_count;
    Station stops[HSR_MAX_STOPS];
    int initial_seats[HSR_MAX_STOPS - 1];
    int remaining_seats[HSR_MAX_STOPS - 1];
} Train;

typedef struct {
    char train_id[HSR_TRAIN_ID_SIZE];
    char origin[HSR_STATION_SIZE];
    char destination[HSR_STATION_SIZE];
} Trip;

typedef struct {
    Trip trip;
    char phone[HSR_PHONE_SIZE];
    int quantity;
} TicketRequest;

typedef struct {
    int remaining;
    int capacity;
} SeatAvailability;

typedef struct {
    Trip trip;
    int departure_minute;
    int arrival_minute;
    int duration_minutes;
    int remaining;
} TrainMatch;

typedef struct {
    TrainMatch *items;
    size_t count;
} TrainResults;

typedef enum {
    TRAIN_SORT_DURATION,
    TRAIN_SORT_DEPARTURE
} TrainSortKey;

typedef enum {
    ORDER_ACTIVE,
    ORDER_REFUNDED
} OrderStatus;

typedef struct {
    char id[HSR_ID_SIZE];
    TicketRequest request;
    OrderStatus status;
    char source_waitlist_id[HSR_ID_SIZE];
} Order;

typedef struct {
    Order *items;
    size_t count;
} OrderResults;

typedef struct {
    char id[HSR_ID_SIZE];
    TicketRequest request;
} WaitlistEntry;

typedef struct {
    WaitlistEntry *items;
    size_t count;
} WaitlistResults;

#endif
