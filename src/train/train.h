/*
 * 车次模块接口。车次节点只由车次模块管理。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#ifndef HSR_TRAIN_H
#define HSR_TRAIN_H

#include "common.h"

 /*保存所有车次节点的链表头指针，TrainStore T的头指针为 T.head*/
 typedef struct {
    struct TrainNode *head;
} TrainStore;    //方便向更多需求拓展，比如说尾指针tail和长度length等


/* 可以先用 {0} 初始化空表，加载失败时仍为空表。 */
HsrStatus train_load(TrainStore *store, const char *path);   //加载车次。输入链表和车次数据文件路径，返回状态码（const表示只读，不允许修改，*path指针，用于传递字符串）

void train_destroy(TrainStore *store);      //销毁链表                          

HsrStatus train_query(const TrainStore *store, const char *origin,      
                      const char *destination, int quantity, TrainResults *out);       //查询符合条件的车次。输入链表、出发站、目的站、购票数量，输出查询结果，返回状态码（*out将结果传出去，将查询到的结果传递给调用者）

HsrStatus train_sort(TrainResults *results, TrainSortKey key);   //对查询结果进行排序。输入查询结果和排序关键字，返回状态码（*results将排序后的结果传递给调用者）

HsrStatus train_availability(const TrainStore *store, const Trip *trip,
                             SeatAvailability *out);       //查询余票。输入链表、行程信息，输出余票信息，返回状态码

HsrStatus train_reserve(TrainStore *store, const Trip *trip, int quantity);   //扣除余票。输入链表、行程信息、购票数量，返回状态码

HsrStatus train_restore(TrainStore *store, const Trip *trip, int quantity);  //恢复余票。输入链表、行程信息、购票数量，返回状态码

#endif
