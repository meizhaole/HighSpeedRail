/* 各日期分别实例化相同的 C 引擎。JS 保留展示快照，排队、扣票、转单判定由 C 完成。 */
const wasmBytes = Uint8Array.from(atob(wasm64), (c) => c.charCodeAt(0));
const railModule = new WebAssembly.Module(wasmBytes);
const errors = [
  "成功",
  "接口尚未接入",
  "张数超过区间容量或输入有误",
  "未找到对应车次或记录",
  "余票不足",
  "当前仍有足够余票，请直接预订",
  "订单已退票",
  "读写出错",
  "内存不足",
  "当日订单或候补名额已达上限",
];
function checkResult(code) {
  if (code < 0) throw new Error(errors[-code] || "操作失败，请重试");
  return code;
}
function makeEngine() {
  let engine;
  const imports = {
    wasi_snapshot_preview1: {
      random_get(ptr, len) {
        crypto.getRandomValues(new Uint8Array(engine.memory.buffer, ptr, len));
        return 0;
      },
    },
  };
  engine = new WebAssembly.Instance(railModule, imports).exports;
  engine._initialize();
  return engine;
}
function tripInfo(t, a, b) {
  const train = routes[t];
  if (
    !train ||
    !Number.isInteger(a) ||
    !Number.isInteger(b) ||
    a < 0 ||
    a >= b ||
    b >= train.stops.length
  )
    throw new Error("请选择正确的乘车区间");
  const [from, start] = train.stops[a],
    [to, end] = train.stops[b];
  const minutes = end - start;
  // 仅用于界面演示，不是铁路真实票价。
  const price =
    Math.round(minutes * (train.number.startsWith("G") ? 1.96 : 1.45) * 2) / 2;
  return {
    t,
    a,
    b,
    from,
    to,
    start,
    end,
    minutes,
    price,
    number: train.number,
    capacity: Math.min(...train.capacity.slice(a, b)),
  };
}
function findTrips(from, to) {
  const result = [];
  routes.forEach(({ stops }, t) => {
    const a = stops.findIndex((x) => x[0] === from),
      b = stops.findIndex((x) => x[0] === to);
    if (a >= 0 && a < b) result.push(tripInfo(t, a, b));
  });
  return result;
}
class RailSession {
  constructor() {
    this.days = new Map();
    this.orders = [];
    this.waits = [];
    this.history = [];
  }
  day(date) {
    if (!this.days.has(date)) this.days.set(date, makeEngine());
    return this.days.get(date);
  }
  seats(date, trip) {
    return (
      this.days.get(date)?.remaining(trip.t, trip.a, trip.b) ?? trip.capacity
    );
  }
  results(date, from, to, sort = "start") {
    const rows = findTrips(from, to);
    rows.forEach((r) => {
      r.left = this.seats(date, r);
    });
    return rows.sort(
      (x, y) => x[sort] - y[sort] || x.number.localeCompare(y.number),
    );
  }
  stats() {
    const total = this.waits.length;
    const converted = this.waits.filter((w) => w.state === "converted").length;
    const pending = this.waits.filter((w) => w.state === "pending").length;
    return {
      total,
      converted,
      pending,
      cancelled: total - pending - converted,
      rate: total ? `${+((100 * converted) / total).toFixed(2)}%` : "—",
    };
  }
  buy(date, t, a, b, qty, phone, wait = false) {
    const trip = tripInfo(t, a, b);
    if (
      !/^\d{4}-\d{2}-\d{2}$/.test(date) ||
      !/^\d{11}$/.test(phone) ||
      !Number.isInteger(qty) ||
      qty < 1 ||
      qty > 9999
    )
      throw new Error("请检查日期、张数与 11 位手机号");
    const engine = this.day(date);
    new Uint8Array(engine.memory.buffer, engine.phone_buffer(), 12).set(
      new TextEncoder().encode(phone + "\0"),
    );
    const cid = checkResult(engine.reserve(t, a, b, qty, wait ? 1 : 0));
    const list = wait ? this.waits : this.orders;
    const item = {
      id: list.length + 1,
      cid,
      trip,
      date,
      qty,
      phone,
      state: wait ? "pending" : "active",
    };
    list.push(item);
    this.history.push(["buy", date, t, a, b, qty, phone, wait]);
    return item;
  }
  release(id, cancel = false) {
    const item = (cancel ? this.waits : this.orders)[id - 1];
    if (!item || item.state !== (cancel ? "pending" : "active"))
      throw new Error("该记录已处理");
    const engine = this.day(item.date);
    const completed = checkResult(engine.release(item.cid, cancel ? 1 : 0));
    item.state = cancel ? "cancelled" : "refunded";
    // C 保证严格 FIFO。根据实际出队数把同一天的队首映射到新订单号。
    const converted = this.waits
      .filter((w) => w.date === item.date && w.state === "pending")
      .slice(0, completed);
    converted.forEach((w, i) => {
      w.state = "converted";
      w.orderId = this.orders.length + 1;
      this.orders.push({
        id: w.orderId,
        cid: engine.last_order() - completed + i + 1,
        trip: w.trip,
        date: w.date,
        qty: w.qty,
        phone: w.phone,
        state: "active",
        waitId: w.id,
      });
    });
    this.history.push(["release", id, cancel]);
    return {
      converted,
      error:
        errors[engine.last_error()] && engine.last_error()
          ? errors[engine.last_error()]
          : "",
    };
  }
  static restore(events) {
    const session = new RailSession();
    for (const [name, ...args] of events) {
      if (name === "buy") session.buy(...args);
      else if (name === "release") session.release(...args);
      else throw new Error("记录无效");
    }
    return session;
  }
}
