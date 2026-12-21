/* C 的独立测试：链接真实候补与 UI，使用可控的车次、订单替身。 */
#include "mock_order.h"
#include "mock_train.h"
#include "test_support.h"
#include "ui.h"
#include "waitlist.h"

#include <limits.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

/* 部分 Windows CRT 的 tmpfile() 会尝试写盘符根目录，普通用户没有权限。 */
static FILE *test_stream(void)
{
#ifdef _WIN32
    wchar_t name[MAX_PATH + 1];
    /* 使用 CTest 已创建的独立工作目录，不依赖系统临时目录可写。 */
    if (!GetTempFileNameW(L".", L"hsr", 0, name)) return NULL;
    FILE *stream = _wfopen(name, L"w+bD");  /* 关闭时自动清理 */
    if (!stream) DeleteFileW(name);
    return stream;
#else
    return tmpfile();
#endif
}

static const TicketRequest sample = {{"G6154", "韶关", "郴州西"}, "13800000001", 2};
static TrainStore trains;
static OrderStore orders;

static void reset(void)
{
    mock_train_reset();
    mock_order_reset();
    mock_train.availability_status = HSR_OK;
    mock_train.seats = (SeatAvailability){0, 32};
}

static int add(WaitlistQueue *q, const char *mobile, int qty)
{
    TicketRequest r = sample;
    int id = -1;
    strcpy(r.phone, mobile);
    r.quantity = qty;
    CHECK(waitlist_add(q, &trains, &r, &id) == HSR_OK);
    return id;
}

static void test_links(void)
{
    reset();
    WaitlistQueue q = {0};
    WaitlistResults found;
    CHECK(add(&q, sample.phone, 2) == 1 && q.head == q.tail);
    CHECK(add(&q, "13800000002", 1) == 2);
    CHECK(add(&q, sample.phone, 3) == 3);
    CHECK(add(&q, sample.phone, 4) == 4);
    CHECK(waitlist_find_by_phone(&q, sample.phone, &found) == HSR_OK);
    CHECK(found.count == 3 && found.items[0].id == 1 && found.items[1].id == 3);
    CHECK(found.items[2].id == 4 && found.items[2].request.quantity == 4);
    CHECK(waitlist_cancel(&q, 2) == HSR_OK);   /* 中间 */
    CHECK(waitlist_cancel(&q, 2) == HSR_NOT_FOUND);
    CHECK(waitlist_cancel(&q, 4) == HSR_OK);   /* 队尾 */
    CHECK(add(&q, sample.phone, 5) == 5);
    CHECK(waitlist_cancel(&q, 1) == HSR_OK);   /* 队首 */
    CHECK(waitlist_find_by_phone(&q, sample.phone, &found) == HSR_OK);
    CHECK(found.count == 2 && found.items[0].id == 3 && found.items[1].id == 5);
    CHECK(waitlist_cancel(&q, 3) == HSR_OK && q.head == q.tail);
    CHECK(waitlist_cancel(&q, 5) == HSR_OK && !q.head && !q.tail && !q.count);
    CHECK(waitlist_find_by_phone(&q, sample.phone, &found) == HSR_OK && !found.count);
    CHECK(add(&q, sample.phone, 1) == 6 && q.count == 1);
    waitlist_destroy(&q);
    CHECK(!q.head && !q.tail && !q.count && !q.last_id);
    waitlist_destroy(&q);
    waitlist_destroy(NULL);
}

static void test_rejections(void)
{
    reset();
    WaitlistQueue q = {0};
    TicketRequest r = sample;
    WaitlistResults found;
    found.count = 9;
    int id = 77;
    size_t n = 8;
    CHECK(waitlist_add(NULL, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_add(&q, NULL, &r, &id) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_add(&q, &trains, NULL, &id) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_add(&q, &trains, &r, NULL) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_find_by_phone(&q, "123", &found) == HSR_INVALID_ARGUMENT && found.count == 9);
    CHECK(waitlist_find_by_phone(&q, NULL, &found) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_cancel(&q, 0) == HSR_INVALID_ARGUMENT);
    CHECK(waitlist_process(NULL, &trains, &orders, &n) == HSR_INVALID_ARGUMENT && n == 0);
    CHECK(waitlist_process(&q, &trains, &orders, NULL) == HSR_INVALID_ARGUMENT);
    r.phone[2] = 'x';
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r = sample;
    strcpy(r.trip.origin, r.trip.destination);
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r = sample;
    memset(r.trip.train_id, 'A', sizeof r.trip.train_id);
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r = sample;
    strcpy(r.trip.origin, "X\xe4\xb8");  /* 截断的 UTF-8 */
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r = sample;
    r.quantity = 0;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r.quantity = 10000;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    CHECK(!mock_train.availability_calls);
    r.quantity = 33;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_INVALID_ARGUMENT);
    r.quantity = 2;
    mock_train.seats.remaining = 2;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_CONFLICT);
    mock_train.availability_status = HSR_NOT_FOUND;
    CHECK(waitlist_add(&q, &trains, &r, &id) == HSR_NOT_FOUND);
    CHECK(id == 77 && !q.count && !q.last_id && !q.head && !q.tail);
    mock_train.availability_status = HSR_OK;
    mock_train.seats.remaining = 1;
    CHECK(add(&q, sample.phone, 2) == 1);
    waitlist_destroy(&q);
}

static void test_bounds(void)
{
    reset();
    WaitlistQueue q = {0};
    WaitlistResults list;
    int id = 88;
    for (int i = 1; i <= HSR_MAX_WAITLIST; ++i) CHECK(add(&q, sample.phone, 1) == i);
    CHECK(waitlist_add(&q, &trains, &sample, &id) == HSR_LIMIT_REACHED && id == 88);
    CHECK(waitlist_find_by_phone(&q, sample.phone, &list) == HSR_OK);
    CHECK(list.count == HSR_MAX_WAITLIST && list.items[list.count - 1].id == HSR_MAX_WAITLIST);
    CHECK(waitlist_cancel(&q, 1) == HSR_OK);
    CHECK(add(&q, sample.phone, 2) == HSR_MAX_WAITLIST + 1);
    waitlist_destroy(&q);
    q.last_id = INT_MAX - 1;
    CHECK(add(&q, sample.phone, 2) == INT_MAX);
    CHECK(waitlist_add(&q, &trains, &sample, &id) == HSR_LIMIT_REACHED && id == 88);
    waitlist_destroy(&q);
}

static void test_process(void)
{
    reset();
    WaitlistQueue q = {0};
    size_t n = 7;
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_OK && !n && !mock_order.book_calls);
    add(&q, sample.phone, 32);
    add(&q, "13800000002", 1);
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_OK && n == 0);
    CHECK(q.count == 2 && mock_order.book_calls == 1 && mock_order.last_request.quantity == 32);
    mock_order.book_status = HSR_NO_MEMORY;
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_NO_MEMORY && !n && q.count == 2);
    mock_order.book_status = HSR_OK;
    mock_order.fail_on_call = mock_order.book_calls + 2;
    mock_order.failure = HSR_LIMIT_REACHED;
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_LIMIT_REACHED);
    CHECK(n == 1 && q.count == 1 && q.head == q.tail && mock_order.last_request.quantity == 1);
    CHECK(add(&q, sample.phone, 3) == 3);
    CHECK(waitlist_process(&q, &trains, &orders, &n) == HSR_OK && n == 2);
    CHECK(!q.count && !q.head && !q.tail && mock_order.last_request.quantity == 3);
    CHECK(!mock_train.reserve_calls && !mock_train.restore_calls);
    waitlist_destroy(&q);
}

/* 输入和输出都通过 ui_run 借用，既可复现菜单脚本，也能检查 EOF 退出。 */
static char output[16384];
static void run_ui(const char *script, HsrStatus expected)
{
    FILE *in = test_stream(), *out = test_stream();
    CHECK(in && out);
    CHECK(fputs(script, in) != EOF);
    rewind(in);
    CHECK(ui_run(in, out, "data/trains.txt") == expected);
    rewind(out);
    size_t count = fread(output, 1, sizeof output - 1, out);
    CHECK(!ferror(out) && feof(out));
    output[count] = '\0';
    fclose(in);
    fclose(out);
}

#define HAS(text) (strstr(output, (text)) != NULL)
#define WAIT_ONE "5\nG6154\n韶关\n郴州西\n2\n13800000001\n"
#define WAIT_TWO "5\nG6154\n韶关\n郴州西\n1\n13800000002\n"

static void test_input(void)
{
    reset();
    CHECK(ui_run(NULL, stdout, "x") == HSR_INVALID_ARGUMENT);
    CHECK(ui_run(stdin, NULL, "x") == HSR_INVALID_ARGUMENT);
    CHECK(ui_run(stdin, stdout, NULL) == HSR_INVALID_ARGUMENT);
    mock_train.load_status = HSR_FILE_ERROR;
    run_ui("0\n", HSR_FILE_ERROR);
    CHECK(HAS("车次加载失败") && !HAS("请选择"));
    reset();
    mock_train.match = (TrainMatch){"G6154", 1045, 1078, 33, 32};
    run_ui("9\r\nabcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890123456789\r\n"
           "1\r\n韶关\r\n韶关\r\n郴州西\r\n0\n-3\n4x\n9999999999999999999999999\n2\n2\n"
           "6\n1380000000x\n:q\n0", HSR_OK);
    CHECK(HAS("无效选项") && HAS("输入过长") && HAS("不能相同"));
    CHECK(HAS("9999 之间的整数") && HAS("11 位数字") && HAS("已退出"));
    CHECK(HAS("G6154") && HAS("17:25") && HAS("17:58") && HAS("33 分钟"));
    run_ui("1\n:q\n2\nG6154\n韶关\n", HSR_OK);
    CHECK(!mock_order.book_calls && HAS("已退出"));
    run_ui("", HSR_OK);
    CHECK(HAS("已退出"));
    run_ui("2\nG6154\n韶关\n郴州西\n2\n13800000001\n0\n", HSR_OK);
    CHECK(HAS("余票不足") && mock_order.book_calls == 1 && mock_order.last_request.quantity == 2);
    CHECK(strcmp(mock_order.last_request.phone, sample.phone) == 0);
}

static void test_triggers(void)
{
    reset();
    mock_order.find_status = HSR_OK;
    mock_order.result = (Order){7, sample, 0};
    mock_order.refund_status = HSR_OK;
    mock_order.book_status = HSR_OK;
    run_ui(WAIT_ONE "6\n13800000001\n4\n2\n13800000001\n8\n7\n6\n13800000001\n0\n", HSR_OK);
    CHECK(HAS("候补号 1") && HAS("可退订单中选择") && HAS("退票成功"));
    CHECK(mock_order.refund_calls == 1 && mock_order.last_refund_id == 7);
    CHECK(mock_order.book_calls == 1 && HAS("本轮已转单 1 笔") && HAS("没有待处理候补"));
    CHECK(!HAS("13800000001"));
    mock_order.result.refunded = 1;
    run_ui("4\n2\n13800000001\n0\n", HSR_OK);
    CHECK(HAS("没有可退订单") && mock_order.refund_calls == 1);
    reset();
    mock_order.refund_status = HSR_ALREADY_REFUNDED;
    run_ui(WAIT_ONE "4\n1\n7\n7\n9\n0\n", HSR_OK);
    CHECK(HAS("重复办理") && HAS("取消失败") && !mock_order.book_calls && !HAS("候补处理："));
    reset();
    mock_order.refund_status = HSR_OK;
    mock_order.book_status = HSR_NO_MEMORY;
    run_ui(WAIT_ONE "4\n1\n7\n6\n13800000001\n0\n", HSR_OK);
    CHECK(HAS("退票成功") && HAS("候补处理暂停") && HAS("候补号 1") && !HAS("退票失败"));
    reset();
    mock_order.book_status = HSR_OK;
    run_ui(WAIT_ONE WAIT_TWO "7\n1\n0\n", HSR_OK);
    CHECK(HAS("候补已取消") && HAS("本轮已转单 1 笔") && mock_order.book_calls == 1);
    CHECK(mock_order.last_request.quantity == 1);
}

static void test_extras(void)
{
    reset();
    const char *ok = "2\nG6154\n韶关\n郴州西\n2\n13800000001\n1\n8\n0\n";
    run_ui(ok, HSR_OK);
    CHECK(HAS("沿用本次信息") && HAS("候补登记成功") && HAS("累计登记 1 笔") && HAS("等待中 1 笔"));
    CHECK(mock_train.availability_calls == 1);
    run_ui("2\nG6154\n韶关\n郴州西\n2\n13800000001\n2\n8\n0\n", HSR_OK);
    CHECK(HAS("暂无候补记录") && mock_train.availability_calls == 1);
    run_ui("2\nG6154\n韶关\n郴州西\n2\n13800000001\n:q\n8\n0\n", HSR_OK);
    CHECK(HAS("暂无候补记录") && mock_train.availability_calls == 1);
    mock_train.seats.remaining = 2;
    run_ui(ok, HSR_OK);
    CHECK(HAS("余票充足") && HAS("累计登记 0 笔"));
    reset();
    mock_order.book_status = HSR_OK;
    mock_order.fail_on_call = 2;
    mock_order.failure = HSR_LIMIT_REACHED;
    mock_order.refund_status = HSR_OK;
    run_ui(WAIT_ONE WAIT_TWO "4\n1\n1\n7\n2\n8\n0\n", HSR_OK);
    CHECK(HAS("已转单 1 笔，已取消 1 笔，等待中 0 笔") && HAS("转单率：50.00%"));
}

int main(void)
{
    test_extras();
    test_links();
    test_rejections();
    test_bounds();
    test_process();
    test_input();
    test_triggers();
    puts("C: queue, validation, limits, FIFO, input and refund/cancel triggers passed.");
    return EXIT_SUCCESS;
}
