/*
 * 会话内高铁票务系统的常量、状态码和值类型。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_COMMON_H
#define HSR_COMMON_H

#include <stddef.h>

enum {
    HSR_MAX_TRAINS = 32,
    HSR_MAX_ORDERS = 100,
    HSR_MAX_WAITLIST = 100,
    HSR_MAX_STOPS = 16,
    HSR_TRAIN_ID_SIZE = 16,
    HSR_STATION_SIZE = 64,
    HSR_PHONE_SIZE = 12,
    HSR_MINUTES_PER_DAY = 1440,
    HSR_MAX_SEATS_PER_SEGMENT = 9999,
    HSR_TEXT_LINE_SIZE = 2048
};

#define HSR_TRAINS_HEADER "TRAINS|1"

typedef enum {
    HSR_OK = 0,
    HSR_NOT_IMPLEMENTED,
    HSR_INVALID_ARGUMENT,
    HSR_NOT_FOUND,
    HSR_INSUFFICIENT_SEATS,
    HSR_CONFLICT,
    HSR_ALREADY_REFUNDED,
    HSR_FILE_ERROR,
    HSR_NO_MEMORY,
    HSR_LIMIT_REACHED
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
    char train_id[HSR_TRAIN_ID_SIZE];
    int departure_minute;
    int arrival_minute;
    int duration_minutes;
    int remaining;
} TrainMatch;

typedef struct {
    TrainMatch items[HSR_MAX_TRAINS];
    size_t count;
} TrainResults;

typedef enum {
    TRAIN_SORT_DURATION,
    TRAIN_SORT_DEPARTURE
} TrainSortKey;

typedef struct {
    int id;
    TicketRequest request;
    int refunded;
} Order;

typedef struct {
    Order items[HSR_MAX_ORDERS];
    size_t count;
} OrderResults;

typedef struct {
    int id;
    TicketRequest request;
} WaitlistEntry;

typedef struct {
    WaitlistEntry items[HSR_MAX_WAITLIST];
    size_t count;
} WaitlistResults;

#endif
