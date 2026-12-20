/*
 * 会话内高铁票务系统的常量、状态码和值类型。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_COMMON_H   
#define HSR_COMMON_H  //头文件保护，如果没有定义宏HSR_COMMON_H，定义宏HSR_COMMON_H

#include <stddef.h>

/*--------------公共常量------------------- */
enum {
    HSR_MAX_TRAINS = 32,           //最多支持32个车次
    HSR_MAX_ORDERS = 100,          //最多支持100个订单
    HSR_MAX_WAITLIST = 100,        //最多支持100个候补订单
    HSR_MAX_STOPS = 16,            //最多支持16个停靠站
    HSR_TRAIN_ID_SIZE = 16,        //车次编号字符串长度，16
    HSR_STATION_SIZE = 64,         //车站名称字符串长度，64
    HSR_PHONE_SIZE = 12,           //手机号字符串长度，12（11位号码加上1位结束符）
    HSR_MINUTES_PER_DAY = 1440,    //每天的分钟数，24*60=1440
    HSR_MAX_SEATS_PER_SEGMENT = 9999,   //每段区间的最大座位数，9999
    HSR_TEXT_LINE_SIZE = 2048       //文本行的最大长度，2048 
};

#define HSR_TRAINS_HEADER "TRAINS|1"  //车次数据文件的头部标识符，TRAINS|1

/*---------------公共状态码------------------ */
typedef enum {
    HSR_OK = 0,                 //操作成功
    HSR_NOT_IMPLEMENTED,        //功能未实现
    HSR_INVALID_ARGUMENT,       //无效参数
    HSR_NOT_FOUND,              //未找到目标
    HSR_INSUFFICIENT_SEATS,     //座位不足
    HSR_CONFLICT,               //数据冲突，通常用于订单或候补订单的重复请求
    HSR_ALREADY_REFUNDED,       //订单已退款
    HSR_FILE_ERROR,             //文件操作失败
    HSR_NO_MEMORY,              //内存申请失败
    HSR_LIMIT_REACHED           //达到容量上限，如订单或候补订单数量已满
} HsrStatus;


/*----------车次管理相关结构体----------------*/
typedef struct {
    char name[HSR_STATION_SIZE];     //车站名称字符串，长度为64。如广州南
    int minute_of_day;               //当天的分钟数，范围为0~1439，表示车站的到达或出发时间。如480表示08:00
} Station;           //station结构体表示车站信息，比如Station s = {"广州南", 480};

typedef struct {
    char id[HSR_TRAIN_ID_SIZE];             //车次编号字符串，长度为16
    size_t stop_count;                      //size_t表示非负整数（类似int） 停靠站数量
    Station stops[HSR_MAX_STOPS];           //停靠站数组，长度为16，每个元素是一个Station结构体
    int initial_seats[HSR_MAX_STOPS - 1];   //每段区间的初始座位数数组，长度为15
    int remaining_seats[HSR_MAX_STOPS - 1]; //每段区间的剩余座位数数组，长度为15
} Train;          //train结构体表示车次信息，比如Train t = {"G101", 3, {{"广州南", 480}, {"深圳北", 540}, {"上海虹桥", 1200}}, {100, 100}, {80, 90}}; 



/*----------购票相关结构体----------------*/
typedef struct {
    char train_id[HSR_TRAIN_ID_SIZE];       //车次
    char origin[HSR_STATION_SIZE];          //出发站
    char destination[HSR_STATION_SIZE];     //目的站
} Trip;           //trip结构体表示一次行程信息，比如Trip trip = {"G101", "广州南", "上海虹桥"};


typedef struct {
    Trip trip;                      //trip结构体的基础上再加上手机号和购票数量两条信息
    char phone[HSR_PHONE_SIZE];    //手机号
    int quantity;                  //购票数量
} TicketRequest;      //ticketrequest结构体表示购票请求信息，比如TicketRequest req = {{"G101", "广州南", "上海虹桥"}, "13800138000", 2};

typedef struct {
    int remaining;                 //当前可售票数
    int capacity;                  //初始可售票数
} SeatAvailability;    //seatavailability结构体表示座位可用性信息，比如SeatAvailability avail = {80, 100};


/*----------查询和排序相关结构体----------------*/
typedef struct {
    char train_id[HSR_TRAIN_ID_SIZE];     //车次编号
    int departure_minute;                //出发时间的分钟数，范围为0~1439
    int arrival_minute;                 //到达时间的分钟数，范围为0~1439
    int duration_minutes;               //行程持续时间的分钟数，范围为0~1439
    int remaining;                      //当前可售票数
} TrainMatch;       //trainmatch结构体表示查询结果中的单个车次匹配信息，比如TrainMatch match = {"G101", 480, 1200, 720, 80};

typedef struct {
    TrainMatch items[HSR_MAX_TRAINS];   //车次匹配信息数组，长度为32，每个元素是一个TrainMatch结构体
    size_t count;                       //当前匹配的车次数量，范围为0~32
} TrainResults;     //trainresults结构体表示查询结果中的所有车次匹配信息，比如TrainResults results = { {{"G101", 480, 1200, 720, 80}, {"G102", 540, 1260, 720, 90}}, 2};

typedef enum {
    TRAIN_SORT_DURATION,      //按行程持续时间排序
    TRAIN_SORT_DEPARTURE      //按出发时间排序
} TrainSortKey;       //trainsortkey枚举表示车次排序的关键字，可以按行程持续时间或出发时间排序


/*----------订单与候补相关结构体----------------*/
typedef struct {
    int id;                        //订单编号
    TicketRequest request;         //购票请求ticket request结构体
    int refunded;                  //是否已退款，0表示未退款，1表示已退款
} Order;            //order结构体表示订单信息，比如Order order = {1, {{"G101", "广州南", "上海虹桥"}, "13800138000", 2}, 0}; 
typedef struct {
    Order items[HSR_MAX_ORDERS];    //订单数组，长度为100，每个元素是一个Order结构体
    size_t count;                   //当前订单数量，范围为0~100
} OrderResults;     //orderresults结构体表示所有订单信息，比如OrderResults orders = { { {1, {{"G101", "广州南", "上海虹桥"}, "13800138000", 2}, 0}, {2, {{"G102", "深圳北", "上海虹桥"}, "13800138001", 1}, 0} }, 2};

typedef struct {
    int id;                    //候补订单编号
    TicketRequest request;     //购票请求ticket request结构体
} WaitlistEntry;       //waitlistentry结构体表示候补订单信息，比如WaitlistEntry entry = {1, {{"G101", "广州南", "上海虹桥"}, "13800138000", 2}};

typedef struct {
    WaitlistEntry items[HSR_MAX_WAITLIST];   //候补订单数组，长度为100，每个元素是一个WaitlistEntry结构体
    size_t count;                            //当前候补订单数量，范围为0~100·
} WaitlistResults;     //waitlistresults结构体表示所有候补订单信息，比如WaitlistResults waitlist = { { {1, {{"G101", "广州南", "上海虹桥"}, "13800138000", 2}}, {2, {{"G102", "深圳北", "上海虹桥"}, "13800138001", 1}} }, 2};

#endif
