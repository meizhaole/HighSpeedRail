/*
 * B 的独立单元测试：链接真实 order.c 与 A 的替身 mock_train.c。
 * 每个用例先 mock_train_reset()，再配置 reserve_status / restore_status，
 * 检查调用次数、区间和张数，并核对订单表与编号是否保持原样。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "mock_train.h"
#include "order.h"
#include "test_support.h"

static int case_count;
static int check_count;

#define EXPECT(expression)                                                       \
    do {                                                                         \
        ++check_count;                                                            \
        CHECK(expression);                                                        \
    } while (0)

/* 避免 GCC 4.x 对嵌套结构体 {0} 初始化的 -Wmissing-braces 噪声。 */
#define ZERO(object) memset(&(object), 0, sizeof(object))

static void case_begin(const char *name)
{
    ++case_count;
    printf("[%02d] %s\n", case_count, name);
}

static TicketRequest make_request(const char *phone, const char *train_id,
                                 const char *origin, const char *destination,
                                 int quantity)
{
    TicketRequest request;
    ZERO(request);

    strcpy(request.trip.train_id, train_id);
    strcpy(request.trip.origin, origin);
    strcpy(request.trip.destination, destination);
    strcpy(request.phone, phone);
    request.quantity = quantity;
    return request;
}

/* 替身记录的行程是否与请求一致（车次、正向区间）。 */
static void expect_reserve_trip(const TicketRequest *request)
{
    EXPECT(strcmp(mock_train.last_reserve_trip.train_id, request->trip.train_id) == 0);
    EXPECT(strcmp(mock_train.last_reserve_trip.origin, request->trip.origin) == 0);
    EXPECT(strcmp(mock_train.last_reserve_trip.destination, request->trip.destination) == 0);
    EXPECT(mock_train.last_reserve_quantity == request->quantity);
}

static void expect_restore_trip(const TicketRequest *request)
{
    EXPECT(strcmp(mock_train.last_restore_trip.train_id, request->trip.train_id) == 0);
    EXPECT(strcmp(mock_train.last_restore_trip.origin, request->trip.origin) == 0);
    EXPECT(strcmp(mock_train.last_restore_trip.destination, request->trip.destination) == 0);
    EXPECT(mock_train.last_restore_quantity == request->quantity);
}

/* 必测 1：成功订票后按编号和手机号都能查到同一订单，且只扣票一次。 */
static void case_book_and_find(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = -1;
    HsrStatus status;

    case_begin("成功订票，按订单号和手机号查询到同一订单，扣票一次");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;

    status = order_book(&orders, &trains, &request, &id);
    EXPECT(status == HSR_OK);
    EXPECT(id == 1);
    EXPECT(orders.last_id == 1 && orders.head != NULL);
    EXPECT(mock_train.reserve_calls == 1);
    expect_reserve_trip(&request);
    EXPECT(mock_train.restore_calls == 0);

    status = order_find(&orders, id, &order);
    EXPECT(status == HSR_OK);
    EXPECT(order.id == 1 && order.refunded == 0);
    EXPECT(strcmp(order.request.phone, request.phone) == 0);
    EXPECT(strcmp(order.request.trip.train_id, "G6154") == 0);
    EXPECT(strcmp(order.request.trip.origin, "广州南") == 0);
    EXPECT(strcmp(order.request.trip.destination, "郴州西") == 0);
    EXPECT(order.request.quantity == 2);

    status = order_find_by_phone(&orders, request.phone, &results);
    EXPECT(status == HSR_OK);
    EXPECT(results.count == 1);
    EXPECT(results.items[0].id == order.id);
    EXPECT(results.items[0].request.quantity == order.request.quantity);
    EXPECT(results.items[0].refunded == 0);
    EXPECT(mock_train.reserve_calls == 1);   /* 查询不碰 A */
    EXPECT(mock_train.restore_calls == 0);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 必测 2：余票不足时不建单、不占编号，之后成功订票仍从 1 开始。 */
static void case_no_seats(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = -7;

    case_begin("余票不足：没有新订单、编号不变，替身只被调用一次");
    mock_train_reset();   /* 默认 reserve_status = HSR_INSUFFICIENT_SEATS */

    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_INSUFFICIENT_SEATS);
    EXPECT(id == -7);                       /* 失败时 out_id 保持原值 */
    EXPECT(orders.head == NULL && orders.last_id == 0);
    EXPECT(mock_train.reserve_calls == 1);
    expect_reserve_trip(&request);
    EXPECT(mock_train.restore_calls == 0);
    EXPECT(order_find(&orders, 1, &order) == HSR_NOT_FOUND);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 0);

    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
    EXPECT(id == 1 && orders.last_id == 1);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 必测 3：同一订单退两次，首次恢复席位，第二次返回 HSR_ALREADY_REFUNDED。 */
static void case_refund_twice(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "韶关", "郴州西", 16);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = 0;

    case_begin("同一订单退两次：首次恢复席位，第二次返回 HSR_ALREADY_REFUNDED");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
    EXPECT(id == 1);

    mock_train.restore_status = HSR_OK;
    EXPECT(order_refund(&orders, &trains, id) == HSR_OK);
    EXPECT(mock_train.restore_calls == 1);
    expect_restore_trip(&request);
    EXPECT(mock_train.reserve_calls == 1);   /* 退票不重复扣票 */

    EXPECT(order_find(&orders, id, &order) == HSR_OK);
    EXPECT(order.refunded == 1);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 1 && results.items[0].refunded == 1);

    EXPECT(order_refund(&orders, &trains, id) == HSR_ALREADY_REFUNDED);
    EXPECT(mock_train.restore_calls == 1);  /* 重复退票不再调用 A */
    EXPECT(orders.last_id == 1);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 必测 4：A 恢复失败时订单仍有效，可随后再次尝试。 */
static void case_restore_failure(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "长沙南", 3);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = 0;

    case_begin("A 返回恢复失败：订单仍有效，恢复成功后才标记已退");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
    EXPECT(id == 1);

    /* 默认 restore_status = HSR_CONFLICT：恢复超过初始容量 */
    EXPECT(order_refund(&orders, &trains, id) == HSR_CONFLICT);
    EXPECT(mock_train.restore_calls == 1);
    expect_restore_trip(&request);
    EXPECT(order_find(&orders, id, &order) == HSR_OK);
    EXPECT(order.refunded == 0);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 1 && results.items[0].id == 1);
    EXPECT(results.items[0].refunded == 0);

    mock_train.restore_status = HSR_NO_MEMORY;
    EXPECT(order_refund(&orders, &trains, id) == HSR_NO_MEMORY);
    EXPECT(mock_train.restore_calls == 2);
    EXPECT(order_find(&orders, id, &order) == HSR_OK);
    EXPECT(order.refunded == 0);

    mock_train.restore_status = HSR_OK;
    EXPECT(order_refund(&orders, &trains, id) == HSR_OK);
    EXPECT(mock_train.restore_calls == 3);
    EXPECT(order_find(&orders, id, &order) == HSR_OK);
    EXPECT(order.refunded == 1);
    EXPECT(order_refund(&orders, &trains, id) == HSR_ALREADY_REFUNDED);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 参数与请求校验：非法输入不触碰 A，失败时输出参数保持原值。 */
static void case_invalid_arguments(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    TicketRequest bad;
    Order order;
    OrderResults results;
    int id = 77;

    case_begin("参数与请求校验：非法输入不扣票，输出参数保持原值");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;

    order = (Order){999, {{"X", "A", "B"}, "00000000000", 1}, 0};
    ZERO(results);
    results.count = 77;
    results.items[0].id = 888;

    EXPECT(order_book(NULL, &trains, &request, &id) == HSR_INVALID_ARGUMENT);
    EXPECT(order_book(&orders, NULL, &request, &id) == HSR_INVALID_ARGUMENT);
    EXPECT(order_book(&orders, &trains, NULL, &id) == HSR_INVALID_ARGUMENT);
    EXPECT(order_book(&orders, &trains, &request, NULL) == HSR_INVALID_ARGUMENT);
    EXPECT(id == 77);

    EXPECT(order_find(NULL, 1, &order) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find(&orders, 0, &order) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find(&orders, -1, &order) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find(&orders, 1, NULL) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find(&orders, 1, &order) == HSR_NOT_FOUND);
    EXPECT(order.id == 999 && strcmp(order.request.trip.train_id, "X") == 0);

    EXPECT(order_find_by_phone(NULL, request.phone, &results) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find_by_phone(&orders, NULL, &results) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find_by_phone(&orders, "1380013800", &results) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find_by_phone(&orders, "1380013800a", &results) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find_by_phone(&orders, "13800138000", NULL) == HSR_INVALID_ARGUMENT);
    EXPECT(results.count == 77 && results.items[0].id == 888);

    EXPECT(order_refund(NULL, &trains, 1) == HSR_INVALID_ARGUMENT);
    EXPECT(order_refund(&orders, NULL, 1) == HSR_INVALID_ARGUMENT);
    EXPECT(order_refund(&orders, &trains, 0) == HSR_INVALID_ARGUMENT);
    EXPECT(order_refund(&orders, &trains, 99) == HSR_NOT_FOUND);

    /* 手机号：10 位、含字母、12 字节内无结束符 */
    bad = request; strcpy(bad.phone, "1380013800");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.phone, "1380013800a");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; bad.phone[HSR_PHONE_SIZE - 1] = '7';
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);

    /* 车次号：空、小写、非法字符 */
    bad = request; strcpy(bad.trip.train_id, "");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.train_id, "g6154");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.train_id, "G6154-1");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);

    /* 站名：空、同站、首尾空格、分隔符、控制字符 */
    bad = request; strcpy(bad.trip.origin, "");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.destination, "广州南");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.origin, " 广州南");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.origin, "广州南 ");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.origin, "广州|南");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.origin, "广州;南");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.destination, "郴州\t西");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);

    /* 张数：0、负数、超过 9999 */
    bad = request; bad.quantity = 0;
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; bad.quantity = -3;
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; bad.quantity = HSR_MAX_SEATS_PER_SEGMENT + 1;
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);

    EXPECT(id == 77);
    EXPECT(orders.head == NULL && orders.last_id == 0);
    EXPECT(mock_train.reserve_calls == 0 && mock_train.restore_calls == 0);
    EXPECT(mock_train.availability_calls == 0);   /* B 不查询余票，只调用 A 扣票 */

    order_destroy(&orders);
    train_destroy(&trains);
}

/* A 的每种扣票错误码都原样透传，临时节点释放且不消耗编号。 */
static void case_reserve_status_passthrough(void)
{
    static const HsrStatus failures[] = {
        HSR_NOT_FOUND, HSR_INVALID_ARGUMENT, HSR_NO_MEMORY,
        HSR_LIMIT_REACHED, HSR_FILE_ERROR, HSR_CONFLICT, HSR_INSUFFICIENT_SEATS
    };
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    OrderResults results;
    ZERO(results);
    size_t i;
    int id = -1;

    case_begin("A 扣票错误码透传：不挂链、不占号、不泄漏临时节点");
    mock_train_reset();
    for (i = 0; i < sizeof failures / sizeof failures[0]; ++i) {
        mock_train.reserve_status = failures[i];
        id = -1;
        EXPECT(order_book(&orders, &trains, &request, &id) == failures[i]);
        EXPECT(id == -1);
        EXPECT(orders.head == NULL && orders.last_id == 0);
        EXPECT(mock_train.reserve_calls == i + 1);
        expect_reserve_trip(&request);
        EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
        EXPECT(results.count == 0);
    }
    EXPECT(mock_train.restore_calls == 0);

    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
    EXPECT(id == 1 && orders.last_id == 1);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 按手机号查单：多个手机号、已退记录、升序、查不到返回空快照。 */
static void case_find_by_phone(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest a = make_request("13800000000", "G6154", "韶关", "郴州西", 16);
    TicketRequest b = make_request("13900000000", "G1116", "广州南", "武汉", 3);
    TicketRequest a2 = make_request("13800000000", "G9606", "广州南", "长沙南", 1);
    OrderResults results;
    ZERO(results);
    int id = 0;

    case_begin("按手机号查单：有效与已退记录、编号升序、空快照与失败原值");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;

    EXPECT(order_book(&orders, &trains, &a, &id) == HSR_OK && id == 1);
    EXPECT(order_book(&orders, &trains, &b, &id) == HSR_OK && id == 2);
    EXPECT(order_book(&orders, &trains, &a2, &id) == HSR_OK && id == 3);

    EXPECT(order_find_by_phone(&orders, a.phone, &results) == HSR_OK);
    EXPECT(results.count == 2);
    EXPECT(results.items[0].id == 1 && results.items[1].id == 3);
    EXPECT(strcmp(results.items[0].request.trip.train_id, "G6154") == 0);
    EXPECT(strcmp(results.items[1].request.trip.train_id, "G9606") == 0);
    EXPECT(results.items[0].refunded == 0 && results.items[1].refunded == 0);

    EXPECT(order_find_by_phone(&orders, b.phone, &results) == HSR_OK);
    EXPECT(results.count == 1 && results.items[0].id == 2);

    mock_train.restore_status = HSR_OK;
    EXPECT(order_refund(&orders, &trains, 1) == HSR_OK);
    expect_restore_trip(&a);
    EXPECT(order_find_by_phone(&orders, a.phone, &results) == HSR_OK);
    EXPECT(results.count == 2);
    EXPECT(results.items[0].id == 1 && results.items[0].refunded == 1);
    EXPECT(results.items[1].id == 3 && results.items[1].refunded == 0);

    ZERO(results);
    EXPECT(order_find_by_phone(&orders, "13700000000", &results) == HSR_OK);
    EXPECT(results.count == 0);

    results.count = 42;
    results.items[0].id = 555;
    EXPECT(order_find_by_phone(&orders, "1370000000a", &results) == HSR_INVALID_ARGUMENT);
    EXPECT(results.count == 42 && results.items[0].id == 555);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 订单条数上限与编号上限：返回 HSR_LIMIT_REACHED 且不再调用 A。 */
static void case_limits(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 1);
    OrderResults results;
    ZERO(results);
    int i;
    int id;

    case_begin("订单上限 100 与 INT_MAX 编号上限，销毁后编号重置");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    for (i = 1; i <= HSR_MAX_ORDERS; ++i) {
        id = 0;
        EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
        EXPECT(id == i);
    }
    EXPECT(orders.last_id == HSR_MAX_ORDERS);
    EXPECT(mock_train.reserve_calls == (size_t)HSR_MAX_ORDERS);

    id = -9;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_LIMIT_REACHED);
    EXPECT(id == -9 && orders.last_id == HSR_MAX_ORDERS);
    EXPECT(mock_train.reserve_calls == (size_t)HSR_MAX_ORDERS);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == (size_t)HSR_MAX_ORDERS);
    for (i = 0; i < HSR_MAX_ORDERS; ++i) {
        EXPECT(results.items[i].id == i + 1);
    }

    order_destroy(&orders);
    EXPECT(orders.head == NULL && orders.last_id == 0);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 0);

    orders.last_id = INT_MAX;   /* 容器字段公开，模拟编号耗尽 */
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    id = -9;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_LIMIT_REACHED);
    EXPECT(id == -9 && mock_train.reserve_calls == 0);
    EXPECT(orders.head == NULL);

    ZERO(orders);
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK && id == 1);
    order_destroy(&orders);
    train_destroy(&trains);
}

/* 销毁、重复销毁与替身自检。 */
static void case_destroy_and_mock(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = 0;

    case_begin("order_destroy 释放并清零；替身仍能记录调用参数");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK && id == 1);
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK && id == 2);

    order_destroy(&orders);
    EXPECT(orders.head == NULL && orders.last_id == 0);
    EXPECT(order_find(&orders, 1, &order) == HSR_NOT_FOUND);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 0);
    order_destroy(&orders);
    order_destroy(NULL);

    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK && id == 1);
    order_destroy(&orders);

    /* 沿用骨架测试对车次替身自身的检查，确认替身没有写坏。 */
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(train_reserve(&trains, &request.trip, 2) == HSR_OK);
    EXPECT(mock_train.reserve_calls == 1 && mock_train.last_reserve_quantity == 2);
    EXPECT(strcmp(mock_train.last_reserve_trip.train_id, "G6154") == 0);
    EXPECT(train_restore(&trains, &request.trip, 1) == HSR_CONFLICT);
    EXPECT(mock_train.restore_calls == 1 && mock_train.last_restore_quantity == 1);

    train_destroy(&trains);
}

/* 给 C 的联调用例：按手机号筛出有效订单后退票，并复现候补转单的缺票分支。 */
static void case_for_c_ui(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest a = make_request("13800000000", "G6154", "韶关", "郴州西", 16);
    TicketRequest b = make_request("13900000000", "G1116", "广州南", "武汉", 3);
    TicketRequest a2 = make_request("13800000000", "G9606", "广州南", "长沙南", 2);
    OrderResults results;
    ZERO(results);
    Order order;
    ZERO(order);
    int id = 0;
    int chosen = 0;
    size_t i;

    case_begin("C 的菜单用例：按手机号列出有效订单 → 确认编号 → 退票 → 候补转单");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &a, &id) == HSR_OK && id == 1);
    EXPECT(order_book(&orders, &trains, &b, &id) == HSR_OK && id == 2);
    EXPECT(order_book(&orders, &trains, &a2, &id) == HSR_OK && id == 3);

    /* UI：先列出可退记录，用户只能从列表中确认订单号。 */
    EXPECT(order_find_by_phone(&orders, a.phone, &results) == HSR_OK);
    EXPECT(results.count == 2);
    for (i = 0; i < results.count; ++i) {
        if (!results.items[i].refunded && strcmp(results.items[i].request.phone, a.phone) == 0) {
            chosen = results.items[i].id;
            break;
        }
    }
    EXPECT(chosen == 1);

    mock_train.restore_status = HSR_OK;
    EXPECT(order_refund(&orders, &trains, chosen) == HSR_OK);
    expect_restore_trip(&a);
    EXPECT(order_find(&orders, chosen, &order) == HSR_OK && order.refunded == 1);
    EXPECT(order_refund(&orders, &trains, chosen) == HSR_ALREADY_REFUNDED);
    EXPECT(order_find(&orders, 2, &order) == HSR_OK && order.refunded == 0);

    /* waitlist_process：队首缺票时返回 HSR_INSUFFICIENT_SEATS，C 保留队首。 */
    {
        TicketRequest queued = make_request("13700000000", "G6154", "韶关", "郴州西", 32);
        int order_id = -1;
        mock_train.reserve_status = HSR_INSUFFICIENT_SEATS;
        EXPECT(order_book(&orders, &trains, &queued, &order_id) == HSR_INSUFFICIENT_SEATS);
        EXPECT(order_id == -1 && orders.last_id == 3);
        mock_train.reserve_status = HSR_OK;
        EXPECT(order_book(&orders, &trains, &queued, &order_id) == HSR_OK);
        EXPECT(order_id == 4);
        expect_reserve_trip(&queued);
    }

    order_destroy(&orders);
    train_destroy(&trains);
}

int main(void)
{
    case_book_and_find();
    case_no_seats();
    case_refund_twice();
    case_restore_failure();
    case_invalid_arguments();
    case_reserve_status_passthrough();
    case_find_by_phone();
    case_limits();
    case_destroy_and_mock();
    case_for_c_ui();

    printf("[test_order] %d 个用例，%d 项断言全部通过。\n", case_count, check_count);
    return EXIT_SUCCESS;
}
