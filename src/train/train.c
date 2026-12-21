/*
 * 车次模块的空表清理和待实现接口。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "train.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct TrainNode {
    Train data;
    struct TrainNode *next;
} TrainNode;  

//初始化链表（static表示仅能内部调用）
static HsrStatus InitLink(TrainStore *T)
{
    T->head = malloc(sizeof(TrainNode));     //T->head= new TrainNode; 
    if (T->head == NULL)
        return HSR_NO_MEMORY;
    T->head->next = NULL;
    return HSR_OK;
}

//加载车次
HsrStatus train_load(TrainStore *store, const char *path)
{
    //检查参数是否合法
    if(store ==NULL || path == NULL){
        return HSR_INVALID_ARGUMENT;
    }
    //打开文件
    FILE *fp = fopen(path, "r");
    if (!fp) {
        return HSR_FILE_ERROR;    //打开失败
    }
    //成功打开，就初始化链表
    HsrStatus status = InitLink(store);
    if (status != HSR_OK) {
        fclose(fp);
        return status;  // 链表初始化失败，关闭文件并返回错误状态
    }
    //读取文件
    char line[HSR_TEXT_LINE_SIZE];

    if (!fgets(line, sizeof(line), fp)) {   //读取失败
        goto load_error;
    }

    //验证表头是否为"TRAINS|1"
    size_t len = strlen(line);

    if (len > 0 && line[len - 1] == '\n') {
    line[len - 1] = '\0';    //去掉换行符（方便进行比较）
    }

    if (strcmp(line, HSR_TRAINS_HEADER) != 0) {      //如果表头不是"TRAINS|1"
        goto load_error;  // 表头不匹配，统一处理错误
    }

    // 循环读取文件中的每一行车次数据
    TrainNode *tail = store->head;
    while (fgets(line, sizeof(line), fp) != NULL) 
    {
        // 1. 去除行末换行符
        size_t len = strlen(line);

        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }

        // 2. 创建并初始化当前车次
        Train train = {0};   //初始化train结构体为0，确保所有字段都被清零

        // 3. 以 "|" 为分隔符，拆分车次数据
        char *id = strtok(line, "|");              // 车次编号
        char *station_msg = strtok(NULL, "|");     // 站点信息
        char *remain_tickets = strtok(NULL, "|");  // 区间余票

        // 检查数据是否完整，车次编号是否过长
        if (!id || !station_msg || !remain_tickets ||strlen(id) >= HSR_TRAIN_ID_SIZE) {
        goto load_error;      //goto：无条件跳转到load_error标签，统一处理加载失败的情况
        }

        // 4. 保存车次编号
        strcpy(train.id, id);

        // 5. 解析站点信息
        char *single_station = strtok(station_msg, ";");    //广州南@16:35;韶关@17:25，分割得到广州南@16:35
        while (single_station) {

            // 查找站名与时间之间的分隔符
            char *p = strchr(single_station, '@');

            if (!p || train.stop_count >= HSR_MAX_STOPS) {   //检查是否找到分隔符，或者站点数量是否超过最大限制
                goto load_error;
            }

            // 将一个字符串分割为站名和时间两个字符串
            *p = '\0';   //空字符替换分隔符，将站名和时间分开
            char *station_name = single_station;
            char *station_time = p + 1;  //注意是地址

            // 检查站名长度
            if (strlen(station_name) >= HSR_STATION_SIZE) {
                goto load_error;
            }
            // 保存站点名称
            strcpy(train.stops[train.stop_count].name, station_name);

            // 提取小时和分钟
            int hour, minute;

            if (sscanf(station_time, "%2d:%2d", &hour, &minute) != 2 ||hour < 0 || hour > 23 || minute < 0 || minute > 59) {
                goto load_error;
            }

            // 将时间转换为距离当天零点的分钟数
            train.stops[train.stop_count].minute_of_day =hour * 60 + minute;
            // 站点数量加一
            train.stop_count++;
            // 获取下一个站点
            single_station = strtok(NULL, ";");
        }

        // 6. 解析区间余票
        size_t i = 0;
        char *segment = strtok(remain_tickets, ",");
        while (segment) {
            int ticket;

            // 提取当前区间的票数，并检查是否合法
            if (sscanf(segment, "%5d", &ticket) != 1 ||i >= HSR_MAX_STOPS - 1 ||ticket < 0 || ticket > HSR_MAX_SEATS_PER_SEGMENT) {
                goto load_error;
            }

            // 保存初始票数和剩余票数
            train.initial_seats[i] = ticket;
            train.remaining_seats[i] = ticket;

            // 区间数量加一
            i++;

            // 获取下一个区间的票数
            segment = strtok(NULL, ",");
        }

        // 7. 检查站点数量与区间数量是否匹配
        if (train.stop_count < 2 || i != train.stop_count - 1) {
            goto load_error;
        }

    // 8. 创建车次节点并插入链表
        TrainNode *new_node = malloc(sizeof(TrainNode));
        if (!new_node) {
            fclose(fp);
            train_destroy(store);
            return HSR_NO_MEMORY;
        }
        new_node->data = train;           
        new_node->next =NULL;
        tail->next = new_node;   
        tail = new_node;     //尾插法创建列表
    }

    // 检查文件读取过程中是否发生错误
    if (ferror(fp)) {
        goto load_error;
    }

    // 文件读取完成，关闭文件
    fclose(fp);
    return HSR_OK;

    // 统一处理加载失败的情况
    load_error:
        fclose(fp);                //关闭文件
        train_destroy(store);      //销毁链表
        return HSR_FILE_ERROR;     //返回状态码

}


//销毁链表
void train_destroy(TrainStore *store)
{
   if(store==NULL){
    return;
   }

   TrainNode *p = store->head;
   TrainNode *q;
   while(p){
    q=p;
    p=p->next;
    free(q);
   }
   store->head=NULL;   //将头指针置为NULL，表示链表为空
}


// 查询符合条件的车次
HsrStatus train_query(const TrainStore *store, const char *origin,const char *destination, int quantity, TrainResults *out)
{
    // 1. 检查参数是否合法
    if (strcmp(origin, destination) == 0) {
        return HSR_INVALID_ARGUMENT;
    }
    if (!store || !origin || !destination || !out || quantity <= 0) {
        return HSR_INVALID_ARGUMENT;
    }

    // 2. 初始化查询结果数量
    out->count = 0;

    // 如果链表尚未初始化，直接返回空结果
    if (!store->head) {
        return HSR_OK;
    }

    // 3. 指向第一个有效车次节点
    TrainNode *p = store->head->next;

    // 4. 遍历整个车次链表
    while (p) {
        int start = -1;    // 出发站下标，-1表示未找到
        int end = -1;      // 目的站下标，-1表示未找到

        // 5. 遍历当前车次的站点数组
        for (size_t i = 0; i < p->data.stop_count; i++) {

            // 查找出发站
            if (strcmp(p->data.stops[i].name, origin) == 0)
                start = i;

            // 查找目的站
            if (strcmp(p->data.stops[i].name, destination) == 0)
                end = i;
        }

        // 6. 如果站点不存在或站点顺序不正确，跳过当前车次
        if (start < 0 || end < 0 || start >= end) {
            p = p->next;
            continue;
        }

        // 7. 初始化最小余票
        int min_seats = p->data.remaining_seats[start];

        // 遍历途经的所有区间，寻找最小余票
        for (int i = start + 1; i < end; i++) {
            if (p->data.remaining_seats[i] < min_seats)
                min_seats = p->data.remaining_seats[i];
        }

        // 8. 如果余票不足，跳过当前车次
        if (min_seats < quantity) {
            p = p->next;
            continue;
        }

        // 9. 检查查询结果是否达到容量上限，防止数组越界
        if (out->count >= HSR_MAX_TRAINS)
            return HSR_LIMIT_REACHED;

        // 10. 指向查询结果数组中下一个待填写的位置
        TrainMatch *match = &out->items[out->count];

        // 保存车次编号
        strcpy(match->train_id, p->data.id);

        // 保存出发时间
        match->departure_minute = p->data.stops[start].minute_of_day;

        // 保存到达时间
        match->arrival_minute = p->data.stops[end].minute_of_day;

        // 计算乘车耗时（当天到达）
        match->duration_minutes = match->arrival_minute - match->departure_minute;

        // 保存该行程的剩余票数
        match->remaining = min_seats;

        // 查询结果数量加一
        out->count++;

        // 11. 移动到下一个车次节点
        p = p->next;
    }

    // 查询完成
    return HSR_OK;
} 


// 对查询结果进行排序（冒泡排序）
HsrStatus train_sort(TrainResults *results, TrainSortKey key)
{
    // 1. 检查指针及数组容量是否合法
    if (!results || results->count > HSR_MAX_TRAINS) {
        return HSR_INVALID_ARGUMENT;
    }

    // 2. 检查排序方式是否合法
    if (key != TRAIN_SORT_DURATION && key != TRAIN_SORT_DEPARTURE) {
        return HSR_INVALID_ARGUMENT;
    }

    // 3. 如果元素数量小于2，无需排序
    if (results->count < 2) {
        return HSR_OK;
    }

    // 4. 按出发时间升序排列
    if (key == TRAIN_SORT_DEPARTURE) 
    {
        int flag = 1;  // 记录是否发生交换

        // 直到某一趟没有发生交换时结束排序,即flag=0
        while (flag) 
        {
            flag = 0;
            // 依次比较相邻车次的出发时间
            for (size_t i = 0; i + 1 < results->count; i++) 
            {
                // 如果前一个车次出发时间更晚，则交换位置
                int currentTime = results->items[i].departure_minute;
                int nextTime = results->items[i + 1].departure_minute;

                if (currentTime > nextTime ||
                    (currentTime == nextTime &&
                        strcmp(results->items[i].train_id, results->items[i + 1].train_id) > 0))
                {
                    TrainMatch t = results->items[i];   //用t暂存前一个车次的信息
                    results->items[i] = results->items[i + 1];
                    results->items[i + 1] = t;
                    flag = 1;  // 本轮发生交换，需要继续排序
                }
            }
        }
    }
    // 5. 按乘车耗时升序排列
    else 
    {
        int flag = 1;  // 记录是否发生交换

        // 直到某一趟没有发生交换时结束排序
        while (flag) 
        {
            flag = 0;
            // 依次比较相邻车次的乘车耗时
            for (size_t i = 0; i + 1 < results->count; i++) 
            {
                // 如果前一个车次耗时更长，则交换位置
                int currentTime = results->items[i].duration_minutes;
                int nextTime = results->items[i + 1].duration_minutes;

                if (currentTime > nextTime ||
                    (currentTime == nextTime &&
                        strcmp(results->items[i].train_id, results->items[i + 1].train_id) > 0))
                {
                    TrainMatch t = results->items[i];
                    results->items[i] = results->items[i + 1];
                    results->items[i + 1] = t;

                    flag = 1;  // 本轮发生交换，需要继续排序
                }
            }
        }
    }

    // 6. 排序完成
    return HSR_OK;
}


// 根据车次编号查找对应的车次节点
static TrainNode *FindTrain(const TrainStore *store,const char *train_id)
{
    // 1. 检查参数及链表是否为空
    if(!store || !train_id) {
        return NULL;
    }
    // 2. 定义指针，指向第一个有效节点
    TrainNode *p = store->head ? store->head->next : NULL;
    // 3. 遍历链表，比较车次编号
    while (p) 
    {
        // 4. 如果找到匹配的车次编号，则返回该节点
        if (strcmp(p->data.id, train_id) == 0) {
            return p;
        }
        p = p->next;
    }
    // 5. 未找到则返回NULL
    return NULL;
}

// 根据站名查找其在车次中的下标
static int FindStation(const Train *train, const char *station_name)
{
    // 1. 检查参数是否合法
    if (!train || !station_name) {
        return -1;
    }
    // 2. 遍历当前车次的站点数组
    for (size_t i = 0; i < train->stop_count; i++) {
        // 3. 如果找到匹配的站名，则返回该下标
        if (strcmp(train->stops[i].name, station_name) == 0) {
            return (int)i;
        }
    }
    // 4. 未找到则返回-1
    return -1;
}


//查询指定车次的余票
HsrStatus train_availability(const TrainStore *store,const Trip *trip, SeatAvailability *out)
{
    // 1. 检查三个指针参数是否合法
    if (!store || !trip || !out) {
        return HSR_INVALID_ARGUMENT;
    }
    if (strcmp(trip->origin, trip->destination) == 0) {
        return HSR_INVALID_ARGUMENT;
    }
    // 2. 调用 FindTrain 查找指定车次
    TrainNode *p = FindTrain(store, trip->train_id);
    // 3. 如果未找到车次，返回 HSR_NOT_FOUND
    if (!p) {
        return HSR_NOT_FOUND;
    }
    // 4. 调用 FindStation 获取出发站和目的站下标
    int start = FindStation(&p->data, trip->origin);
    int end = FindStation(&p->data, trip->destination);
    // 5. 判断站点是否存在以及先后顺序是否合法
    // 检查站点是否存在
    if (start < 0 || end < 0) {
        return HSR_NOT_FOUND;
    }
    // 检查站点先后顺序
    if (start > end) {
        return HSR_NOT_FOUND;
    }

    // 6. 初始化剩余票数和初始容量
    out->remaining = p->data.remaining_seats[start];
    out->capacity = p->data.initial_seats[start];

    // 7. 遍历途经区间
    for (int i = start + 1; i < end; i++) {
        // 更新最小剩余票数
        if(p->data.remaining_seats[i] < out->remaining) 
        {
            out->remaining = p->data.remaining_seats[i];
        }
        // 更新最小初始容量
        if(p->data.initial_seats[i] < out->capacity) 
        {
            out->capacity = p->data.initial_seats[i];
        }
    }

    // 8. 查询成功
    return HSR_OK;
}


// 扣除余票
HsrStatus train_reserve(TrainStore *store,const Trip *trip, int quantity)
{
    // 1. 检查参数是否合法
    if( quantity <= 0 || !store || !trip) {
        return HSR_INVALID_ARGUMENT;
    }
    // 2. 调用 train_availability 查询余票
    SeatAvailability seat;
    HsrStatus status = train_availability(store, trip, &seat);

    // 查询余票失败，返回对应状态码
    if (status != HSR_OK) {
        return status;  
    }
    // 3. 判断余票是否充足
    if (quantity > seat.capacity) {   // 申请张数超过区间的初始容量
        return HSR_INVALID_ARGUMENT;
    }
    if(seat.remaining < quantity) {    //// 初始容量够，但当前余票不够
        return HSR_INSUFFICIENT_SEATS;
    }
    // 4. 调用 FindTrain 查找车次节点
    TrainNode *p = FindTrain(store, trip->train_id);
    // 5. 调用 FindStation 获取起终点下标
    int start = FindStation(&p->data, trip->origin);
    int end = FindStation(&p->data, trip->destination);
    // 6. 遍历途经区间，扣减余票
    for (int i = start; i < end; i++) {
        p->data.remaining_seats[i] = p->data.remaining_seats[i] - quantity;
    }

    // 7. 返回成功状态码
    return HSR_OK;
}


// 恢复指定行程的余票
HsrStatus train_restore(TrainStore *store, const Trip *trip, int quantity)
{
    // 1. 检查参数是否合法
    if (quantity <= 0 || !store || !trip) {
        return HSR_INVALID_ARGUMENT;
    }
    if (strcmp(trip->origin, trip->destination) == 0) {
        return HSR_INVALID_ARGUMENT;
    }

    // 2. 调用 FindTrain 查找指定车次
    TrainNode *p = FindTrain(store, trip->train_id);

    // 3. 如果未找到车次，返回 HSR_NOT_FOUND
    if (!p) {
        return HSR_NOT_FOUND;
    }

    // 4. 调用 FindStation 获取出发站和目的站下标
    int start = FindStation(&p->data, trip->origin);
    int end = FindStation(&p->data, trip->destination);

    // 5. 检查站点是否存在
    if (start < 0 || end < 0) {
        return HSR_NOT_FOUND;
    }

    // 6. 检查站点先后顺序是否合法
    if (start > end) {
        return HSR_NOT_FOUND;
    }

    // 7. 检查所有途经区间恢复后的余票是否超过初始容量
    for (int i = start; i < end; i++) {
        // 如果超过初始容量，返回 HSR_CONFLICT
       if(p->data.remaining_seats[i] + quantity > p->data.initial_seats[i]) {
            return HSR_CONFLICT;  // 恢复后余票超过初始容量，返回冲突状态码
        }

    }

    // 8. 遍历所有途经区间，恢复余票
    for (int i = start; i < end; i++) {
        p->data.remaining_seats[i] += quantity;

    }

    // 9. 返回成功状态码
    return HSR_OK;
}
