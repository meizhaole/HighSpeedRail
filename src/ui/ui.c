/* C 的终端入口。所有操作共享本次会话，输入输出流由调用者持有。 */
#include "ui.h"
#include "waitlist.h"
#include "../request_checks.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    FILE *in;
    FILE *out;
    TrainStore trains;
    OrderStore orders;
    WaitlistQueue queue;
    unsigned registered, cancelled, converted;
    int done;
} Session;

static const char *reason(HsrStatus status)
{
    switch (status) {
    case HSR_OK:                 return "操作成功";
    case HSR_INVALID_ARGUMENT:   return "参数不合法或张数超过区间容量";
    case HSR_NOT_FOUND:          return "未找到对应记录，请核对编号、车次和站点方向";
    case HSR_INSUFFICIENT_SEATS: return "余票不足，可在菜单 5 登记候补";
    case HSR_CONFLICT:           return "当前余票与本次操作冲突";
    case HSR_ALREADY_REFUNDED:   return "该订单已退票，不能重复办理";
    case HSR_FILE_ERROR:         return "文件或输入输出错误";
    case HSR_NO_MEMORY:          return "内存不足";
    case HSR_LIMIT_REACHED:      return "已达到本次运行的记录数或编号上限";
    case HSR_NOT_IMPLEMENTED:    return "对应模块尚未接入";
    default:                     return "未知错误";
    }
}

/* 整行消费，避免过长输入的尾巴变成下一次菜单选择。:q 放弃当前操作。 */
static int read_line(Session *s, const char *prompt, char *text, size_t size)
{
    for (;;) {
        if (fputs(prompt, s->out) == EOF || fflush(s->out) == EOF) {
            s->done = 1;
            return 0;
        }
        size_t len = 0;
        int ch, invalid = 0;
        while ((ch = fgetc(s->in)) != EOF && ch != '\n') {
            if (ch == '\0' || len + 1 >= size) invalid = 1;
            else text[len++] = (char)ch;
        }
        if (ch == EOF && (ferror(s->in) || (len == 0 && !invalid))) {
            s->done = 1;
            return 0;
        }
        if (invalid) {
            fputs("输入过长或含非法字符，请重新输入。\n", s->out);
            continue;
        }
        if (len && text[len - 1] == '\r') --len;
        text[len] = '\0';
        return strcmp(text, ":q") != 0;
    }
}

static int number(Session *s, const char *prompt, int min, int max, int *out)
{
    char text[64];
    while (read_line(s, prompt, text, sizeof text)) {
        if (text[0] && text[strspn(text, "0123456789")] == '\0') {
            errno = 0;
            long value = strtol(text, NULL, 10);
            if (!errno && value >= min && value <= max) {
                *out = (int)value;
                return 1;
            }
        }
        if (min == 0) fprintf(s->out, "无效选项，请输入 0 至 %d。\n", max);
        else fprintf(s->out, "请输入 %d 至 %d 之间的整数。\n", min, max);
    }
    return 0;
}

static int field(Session *s, const char *prompt, char *out, size_t size,
                 int (*valid)(const char *), const char *hint)
{
    char text[HSR_STATION_SIZE + 1];  /* 允许最长站名后紧跟 CRLF */
    while (read_line(s, prompt, text, sizeof text)) {
        size_t len = strlen(text);
        if (len < size && valid(text)) {
            memcpy(out, text, len + 1);
            return 1;
        }
        fprintf(s->out, "%s\n", hint);
    }
    return 0;
}

static int phone(Session *s, char *out)
{
    return field(s, "手机号：", out, HSR_PHONE_SIZE, valid_phone, "手机号必须是 11 位数字。");
}

static int route(Session *s, Trip *trip)
{
    const char *hint = "请输入有效站名（不超过 63 字节，不带首尾空格）。";
    if (!field(s, "出发地：", trip->origin, sizeof trip->origin, valid_station, hint)) return 0;
    while (field(s, "到达地：", trip->destination, sizeof trip->destination, valid_station, hint)) {
        if (strcmp(trip->origin, trip->destination) != 0) return 1;
        fputs("出发地和到达地不能相同。\n", s->out);
    }
    return 0;
}

static int read_request(Session *s, TicketRequest *r)
{
    return field(s, "车次：", r->trip.train_id, sizeof r->trip.train_id, valid_train_id,
                 "车次应为 1 至 15 位大写字母或数字。") && route(s, &r->trip) &&
           number(s, "张数：", 1, HSR_MAX_SEATS_PER_SEGMENT, &r->quantity) && phone(s, r->phone);
}

/* 展示层只使用查询快照，标注所有并列最优车次，不改变 A 的排序和库存。 */
static void show_matches(FILE *out, const TrainResults *results)
{
    if (!results->count) {
        fputs("没有满足张数的车次。已知车次且暂时缺票时，可选 5 登记候补。\n", out);
        return;
    }
    int earliest = results->items[0].departure_minute;
    int fastest = results->items[0].duration_minutes;
    for (size_t i = 1; i < results->count; ++i) {
        const TrainMatch *m = &results->items[i];
        if (m->departure_minute < earliest) earliest = m->departure_minute;
        if (m->duration_minutes < fastest) fastest = m->duration_minutes;
    }
    fputs("车次        出发    到达    运行时长    区间余票\n", out);
    for (size_t i = 0; i < results->count; ++i) {
        const TrainMatch *m = &results->items[i];
        fprintf(out, "%-10s  %02d:%02d   %02d:%02d   %3d 分钟    %d 张", m->train_id,
                m->departure_minute / 60, m->departure_minute % 60,
                m->arrival_minute / 60, m->arrival_minute % 60, m->duration_minutes, m->remaining);
        if (m->departure_minute == earliest) fputs("  [最早出发]", out);
        if (m->duration_minutes == fastest) fputs("  [用时最短]", out);
        fputc('\n', out);
    }
    fputs("选好车次后，回到菜单选 2 订票。\n", out);
}

static void query_trains(Session *s)
{
    Trip trip = {0};
    int qty, key;
    if (!route(s, &trip) || !number(s, "张数：", 1, HSR_MAX_SEATS_PER_SEGMENT, &qty) ||
        !number(s, "排序方式（1 出发时间，2 运行时长）：", 1, 2, &key)) return;
    TrainResults matches;
    HsrStatus status = train_query(&s->trains, trip.origin, trip.destination, qty, &matches);
    if (status == HSR_OK) {
        status = train_sort(&matches, key == 1 ? TRAIN_SORT_DEPARTURE : TRAIN_SORT_DURATION);
    }
    if (status == HSR_OK) show_matches(s->out, &matches);
    else fprintf(s->out, "查票失败：%s。\n", reason(status));
}

/* 两个登记入口都要重新核实区间容量和实时余票。 */
static void register_wait(Session *s, const TicketRequest *r)
{
    int id;
    HsrStatus status = waitlist_add(&s->queue, &s->trains, r, &id);
    if (status == HSR_OK) {
        ++s->registered;
        fprintf(s->out, "候补登记成功，候补号：%d。\n", id);
    } else if (status == HSR_CONFLICT) fputs("余票充足，请选 2 直接订票。\n", s->out);
    else fprintf(s->out, "候补登记失败：%s。\n", reason(status));
}

static void book(Session *s)
{
    TicketRequest r = {0};
    if (!read_request(s, &r)) return;
    int id;
    HsrStatus status = order_book(&s->orders, &s->trains, &r, &id);
    if (status == HSR_OK) fprintf(s->out, "订票成功，订单号：%d。\n", id);
    else if (status == HSR_INSUFFICIENT_SEATS) {
        int answer;
        if (number(s, "余票不足。沿用本次信息登记候补？（1 确认，2 返回）：", 1, 2, &answer)
            && answer == 1) register_wait(s, &r);
    } else fprintf(s->out, "订票失败：%s。\n", reason(status));
}

static void show_trip(FILE *out, const TicketRequest *r)
{
    fprintf(out, "%s  %s → %s  %d 张  尾号 %s\n", r->trip.train_id,
            r->trip.origin, r->trip.destination, r->quantity, r->phone + (HSR_PHONE_SIZE - 1) - 4);
}

static void show_order(FILE *out, const Order *order)
{
    fprintf(out, "订单号 %d  [%s]  ", order->id, order->refunded ? "已退票" : "有效");
    show_trip(out, &order->request);
}

/* 手机号退票只能选择刚才列出的有效订单，不能借此退掉其他乘客的订单。 */
static int list_orders(Session *s, int for_refund, int *chosen)
{
    char mobile[HSR_PHONE_SIZE];
    if (!phone(s, mobile)) return 0;
    OrderResults results;
    HsrStatus status = order_find_by_phone(&s->orders, mobile, &results);
    if (status != HSR_OK) {
        fprintf(s->out, "查询订单失败：%s。\n", reason(status));
        return 0;
    }
    size_t shown = 0;
    for (size_t i = 0; i < results.count; ++i) {
        const Order *order = &results.items[i];
        if (for_refund && order->refunded) continue;
        show_order(s->out, order);
        ++shown;
    }
    if (!shown) fputs(for_refund ? "没有可退订单。\n" : "没有找到订单。\n", s->out);
    if (!shown || !for_refund) return 0;

    while (number(s, "输入上方订单号确认退票（:q 返回）：", 1, INT_MAX, chosen)) {
        for (size_t i = 0; i < results.count; ++i) {
            const Order *order = &results.items[i];
            if (order->id == *chosen && !order->refunded &&
                strcmp(order->request.phone, mobile) == 0) return 1;
        }
        fputs("请从此手机号的可退订单中选择。\n", s->out);
    }
    return 0;
}

static void query_orders(Session *s)
{
    int mode, id;
    if (!number(s, "查询方式（1 订单号，2 手机号）：", 1, 2, &mode)) return;
    if (mode == 2) {
        list_orders(s, 0, NULL);
        return;
    }
    if (!number(s, "订单号：", 1, INT_MAX, &id)) return;
    Order order;
    HsrStatus status = order_find(&s->orders, id, &order);
    if (status == HSR_OK) show_order(s->out, &order);
    else fprintf(s->out, "查询订单失败：%s。\n", reason(status));
}

/* 两种触发途径共用一个出口。即使中途出错，也累计已成功的订单。 */
static void process_waitlist(Session *s)
{
    size_t processed;
    HsrStatus status = waitlist_process(&s->queue, &s->trains, &s->orders, &processed);
    s->converted += (unsigned)processed;
    fprintf(s->out, "候补处理：本轮已转单 %u 笔，仍在等待 %u 笔。\n",
            (unsigned)processed, (unsigned)s->queue.count);
    if (status != HSR_OK) fprintf(s->out, "候补处理暂停：%s。\n", reason(status));
    else if (s->queue.count) fputs("队首余票不足，后续申请按顺序等待。\n", s->out);
}

static void refund(Session *s)
{
    int mode, id;
    if (!number(s, "退票方式（1 订单号，2 手机号）：", 1, 2, &mode)) return;
    if (mode == 2) {
        if (!list_orders(s, 1, &id)) return;
    } else if (!number(s, "输入订单号确认退票（:q 返回）：", 1, INT_MAX, &id)) {
        return;
    }
    HsrStatus status = order_refund(&s->orders, &s->trains, id);
    if (status != HSR_OK) {
        fprintf(s->out, "退票失败：%s。\n", reason(status));
        return;
    }
    fprintf(s->out, "退票成功，订单号：%d。\n", id);
    process_waitlist(s);
}

static void join_queue(Session *s)
{
    TicketRequest r = {0};
    if (read_request(s, &r)) register_wait(s, &r);
}

static void query_queue(Session *s)
{
    char mobile[HSR_PHONE_SIZE];
    if (!phone(s, mobile)) return;
    WaitlistResults results;
    HsrStatus status = waitlist_find_by_phone(&s->queue, mobile, &results);
    if (status != HSR_OK) {
        fprintf(s->out, "查询候补失败：%s。\n", reason(status));
        return;
    }
    if (!results.count) fputs("没有待处理候补，可选 3 查询已生成的订单。\n", s->out);
    for (size_t i = 0; i < results.count; ++i) {
        fprintf(s->out, "候补号 %d  ", results.items[i].id);
        show_trip(s->out, &results.items[i].request);
    }
}

static void cancel(Session *s)
{
    int id;
    if (!number(s, "输入候补号确认取消（:q 返回）：", 1, INT_MAX, &id)) return;
    HsrStatus status = waitlist_cancel(&s->queue, id);
    if (status != HSR_OK) {
        fprintf(s->out, "取消失败：%s。\n", reason(status));
        return;
    }
    ++s->cancelled;
    fprintf(s->out, "候补已取消，候补号：%d。\n", id);
    process_waitlist(s);
}

static void show_stats(Session *s)
{
    fprintf(s->out, "本次候补：累计登记 %u 笔，已转单 %u 笔，已取消 %u 笔，等待中 %u 笔。\n",
            s->registered, s->converted, s->cancelled, (unsigned)s->queue.count);
    if (s->registered)
        fprintf(s->out, "转单率：%.2f%%（已转单 / 累计登记，按申请笔数计算）\n",
                100.0 * s->converted / s->registered);
    else fputs("暂无候补记录，暂不计算转单率。\n", s->out);
}

/* 扩展菜单：在末尾追加名称和处理函数即可，编号和输入范围自动更新。 */
static const struct {
    const char *label;
    void (*run)(Session *);
} actions[] = {
    {"查询车次", query_trains}, {"订票", book}, {"查询订单", query_orders}, {"退票", refund},
    {"登记候补", join_queue}, {"查询候补", query_queue}, {"取消候补", cancel}, {"候补统计", show_stats}
};

static void menu(Session *s, int preview)
{
    const int count = (int)(sizeof actions / sizeof actions[0]);
    fputs("\n高铁票务管理系统\n办理业务时输入 :q 可返回菜单。\n", s->out);
    if (preview) fputs("车次模块尚未接入，当前仅可预览菜单。\n", s->out);
    while (!s->done && !ferror(s->out)) {
        fputc('\n', s->out);
        for (int i = 0; i < count; ++i) {
            fprintf(s->out, "%d %s%s", i + 1, actions[i].label, (i + 1) % 4 ? "    " : "\n");
        }
        fputs("0 退出\n", s->out);
        int choice;
        if (!number(s, "请选择：", 0, count, &choice) || choice == 0) break;
        if (preview) {
            fputs("该业务功能未实现，请接入车次模块后重试。\n", s->out);
            continue;
        }
        actions[choice - 1].run(s);
    }
    if (!ferror(s->in) && !ferror(s->out)) fputs("已退出。\n", s->out);
}

HsrStatus ui_run(FILE *input, FILE *output, const char *train_path)
{
    if (!input || !output || !train_path || !*train_path) return HSR_INVALID_ARGUMENT;
    Session s = {0};
    s.in = input;
    s.out = output;
    HsrStatus status = train_load(&s.trains, train_path);
    if (status == HSR_OK || status == HSR_NOT_IMPLEMENTED) {
        /* 只在团队尚未完成 A 的加载接口时沿用只读预览，不伪造车次。 */
        menu(&s, status == HSR_NOT_IMPLEMENTED);
        status = HSR_OK;
    } else {
        fprintf(output, "车次加载失败：%s。\n", reason(status));
    }
    waitlist_destroy(&s.queue);
    order_destroy(&s.orders);
    train_destroy(&s.trains);
    if (fflush(output) == EOF || ferror(input) || ferror(output)) return HSR_FILE_ERROR;
    return status;
}
