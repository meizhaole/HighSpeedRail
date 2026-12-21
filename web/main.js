"use strict";
const $ = (q, p = document) => p.querySelector(q);
const page = $("#page"),
  modal = $("#modal");
const icons = {
  user: '<circle cx="12" cy="8" r="4"/><path d="M4 21v-1a8 6 0 0 1 16 0v1"/>',
  pin: '<path d="M20 10c0 5.5-8 12-8 12S4 15.5 4 10a8 8 0 1 1 16 0Z"/><circle cx="12" cy="10" r="2.7"/>',
  down: '<path d="m6 9 6 6 6-6"/>',
  right: '<path d="m9 6 6 6-6 6"/>',
  left: '<path d="m15 6-6 6 6 6"/>',
  date: '<rect x="3" y="5" width="18" height="16" rx="3"/><path d="M3 10h18M7 3v4m10-4v4m-9 7h2m4 0h2m-8 3h2"/>',
  swap: '<path d="M3 8h17l-4.5-4.5M21 16H4l4.5 4.5"/>',
  search: '<circle cx="10.5" cy="10.5" r="7.4"/><path d="m16 16 5.5 5.5"/>',
  ticket:
    '<path d="M2 7a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v3a2 2 0 1 0 0 4v3q0 2-2 2H4a2 2 0 0 1-2-2v-3a2 2 0 1 0 0-4Z"/><path d="M15 5v2m0 4v2m0 4v2"/>',
  clock: '<circle cx="12" cy="12" r="9"/><path d="M12 6v6l4 2"/>',
  play: '<circle cx="12" cy="12" r="9.25"/><path fill="currentColor" stroke="none" d="m10 7.5 6.5 4.5-6.5 4.5z"/>',
  bolt: '<path d="M14 2 4 14h7l-1 8 10-13h-7Z"/>',
  shield:
    '<path d="M12 2q5 3 9 3v6c0 5-4 9-9 11-5-2-9-6-9-11V5q4 0 9-3Z"/><path d="m8 12 3 3 5-6"/>',
  train:
    '<rect x="5" y="3" width="14" height="15" rx="4"/><path d="M5 11h14M8 14.5h1m6 0h1M8 18l-3 3m11-3 3 3M10 6h4"/>',
  close: '<path d="M5 5l14 14M19 5 5 19"/>',
  check: '<path d="m4 12 5 5 11-11"/>',
  up: '<path d="M12 20V4m-6 6 6-6 6 6"/>',
  arrow: '<path d="M2 13h20l-5-5"/>',
  plus: '<path d="M4 12h16M12 4v16"/>',
  minus: '<path d="M4 12h16"/>',
  info: '<circle cx="12" cy="12" r="9.2"/><path d="M12 11v5m0-9v.5"/>',
  phone:
    '<rect x="6" y="2" width="12" height="20" rx="3"/><path d="M11 18h2"/>',
  reset: '<path d="M3 4v6h6M3.5 10a9 9 0 1 1 .8 7"/>',
  queue: '<path d="M8 6h13M8 12h13M8 18h13M3 6h.5M3 12h.5M3 18h.5"/>',
  hot: '<path d="M12 22c-8 0-10-8-5-13 0 2 1 3 2 3 3-3 4-6 3-10 7 5 10 12 6 17-1 2-4 3-6 3Z"/>',
};
const icon = (name, size = 18) =>
  `<svg class="ico" width="${size}" height="${size}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.85" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${icons[name]}</svg>`;
document
  .querySelectorAll("[data-ico]")
  .forEach(
    (e) =>
      (e.outerHTML = icon(e.dataset.ico, e.dataset.ico === "down" ? 14 : 19)),
  );
const pad = (n) => String(n).padStart(2, "0");

const clock = (n) => `${pad(Math.floor(n / 60))}:${pad(n % 60)}`;
const duration = (n) =>
  `${n >= 60 ? Math.floor(n / 60) + "时" : ""}${n % 60 ? pad(n % 60) + "分" : ""}`;
const money = (n) =>
  `<small>¥</small>${Math.floor(n)}${n % 1 ? "<small>.5</small>" : ""}`;
const dateKey = (d) =>
  `${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())}`;
const asDate = (s) => new Date(s + "T12:00:00");
const pretty = (d) => `${+d.slice(5, 7)}月${+d.slice(8)}日`;
const weekday = (d) => "周" + "日一二三四五六"[asDate(d).getDay()];
const safe = (v) =>
  String(v).replace(
    /[&<>"']/g,
    (c) =>
      ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[
        c
      ],
  );
const dates = Array.from({ length: 15 }, (_, i) => {
  const d = new Date();
  d.setDate(d.getDate() + i);
  return dateKey(d);
});
const stations = [...new Set(routes.flatMap((t) => t.stops.map((x) => x[0])))];
const popular = [
  ["广州南", "长沙南"],
  ["广州南", "深圳北"],
  ["韶关", "郴州西"],
];
const sampleMobile = "13800000001";
let query = { from: "广州南", to: "长沙南", date: dates[1], qty: 2 },
  draft = { ...query };
let rail = new RailSession(),
  sort = "start",
  descending = false,
  availableOnly = false,
  expanded = -1;
let activeTab = "all",
  filter = "",
  selected = null,
  stepQty = 1,
  tipTimer,
  actionTarget = null,
  tour = null,
  orderToShow = null;
const memoryKey = "yuntu:session:1";
try {
  const data = JSON.parse(sessionStorage.getItem(memoryKey));
  if (data?.day === dates[0]) {
    rail = RailSession.restore(data.events);
    if (
      stations.includes(data.q.from) &&
      stations.includes(data.q.to) &&
      dates.includes(data.q.date) &&
      Number.isInteger(data.q.qty) &&
      data.q.qty > 0 &&
      data.q.qty <= 9999
    )
      query = { ...data.q };
    draft = { ...query };
  }
} catch {
  /* 文件浏览器禁用存储时仍可在页面内独立运行。 */
}
function save() {
  try {
    sessionStorage.setItem(
      memoryKey,
      JSON.stringify({ day: dates[0], q: query, events: rail.history }),
    );
  } catch {
    /* 内存会话仍有效 */
  }
}
function toast(text) {
  const t = $("#toast");
  t.textContent = text;
  t.classList.add("visible");
  clearTimeout(tipTimer);
  tipTimer = setTimeout(() => t.classList.remove("visible"), 2600);
}
const screenName = () =>
  ["orders", "waiting"].includes(location.hash.slice(1))
    ? location.hash.slice(1)
    : "search";
const routeTitle = (a, b) =>
  `<span class="route-title">${a}${icon("arrow", 26)}${b}</span>`;
const mask = (v) => `${v.slice(0, 3)} **** ${v.slice(-4)}`;
function go(name) {
  closeDialog();
  activeTab = "all";
  filter = "";
  if (screenName() === name) render();
  else location.hash = name;
}
function render() {
  const name = screenName();
  document.querySelectorAll("#nav a").forEach((a) => {
    a.classList.toggle("current", a.hash === "#" + name);
    if (a.hash === "#" + name) a.setAttribute("aria-current", "page");
    else a.removeAttribute("aria-current");
  });
  document.title = `${$("#nav .current").textContent} · 云途高铁`;
  if (name === "search") showSearch();
  else showRecords();
}
window.addEventListener("hashchange", () => {
  closeDialog();
  activeTab = "all";
  filter = screenName() === "orders" && orderToShow ? orderToShow : "";
  orderToShow = null;
  render();
  window.scrollTo(0, 0);
});
function field(key, label, ico, value, extra = "") {
  return `<div class="field ${key}"><button data-action="picker" data-key="${key}" aria-label="${label} ${value}" aria-expanded="false"><span class="label">${icon(ico, 16)}${label}</span><span class="val">${value}${extra}</span></button></div>`;
}
function showSearch() {
  draft = { ...query };
  page.innerHTML = `<section class="hero"><div class="wrap"><div class="hero-copy"><h1>下一站，去哪里？</h1>
    <div class="popular"><span>热门路线</span>${popular.map(([a, b], i) => `<button data-action="quick" data-i="${i}">${a}${icon("arrow", 16)}${b}</button>`).join("")}</div></div></div></section>
    <div class="wrap search-wrap"><section id="search-box" aria-label="车票查询"></section>
    <section id="results" aria-label="查询结果"></section></div>`;
  showFields();
  showResults();
}
function showFields() {
  $("#search-box").innerHTML =
    field("from", "出发地", "pin", draft.from) +
    `<button class="swap" data-action="swap" aria-label="交换出发地与目的地" title="交换出发地与目的地">${icon("swap", 21)}</button>` +
    field("to", "目的地", "pin", draft.to) +
    field(
      "date",
      "出发日期",
      "date",
      pretty(draft.date),
      `<small>${weekday(draft.date)}</small>${icon("down", 15)}`,
    ) +
    field("qty", "购票数量", "ticket", `${draft.qty} 张`, icon("down", 15)) +
    `<button class="primary search-btn" data-action="search">${icon("search", 21)}查询车票</button>`;
}
function closePicker() {
  $(".popover")?.remove();
  const b = $('[data-key][aria-expanded="true"]');
  if (b) b.setAttribute("aria-expanded", "false");
}
function openPicker(btn) {
  const open = btn.getAttribute("aria-expanded") === "true";
  closePicker();
  if (open) return;
  const key = btn.dataset.key;
  btn.setAttribute("aria-expanded", "true");
  const panel = document.createElement("div");
  panel.className = `popover ${key}-pop`;
  panel.dataset.key = key;
  if (key === "date") {
    panel.innerHTML = `<strong>选择出发日期</strong><div class="dates">${dates.map((d, i) => `<button class="${d === draft.date ? "picked" : ""}" data-action="pick" data-value="${d}">${i < 2 ? ["今天", "明天"][i] : weekday(d)}<b>${+d.slice(5, 7)}/${d.slice(-2)}</b></button>`).join("")}</div>`;
  } else if (key === "qty") {
    panel.innerHTML = `<strong>购票数量</strong><div class="stepper"><button data-action="adjust" data-delta="-1" aria-label="减少一张">${icon("minus")}</button><input type="text" inputmode="numeric" maxlength="4" aria-label="车票张数" value="${draft.qty}" id="qty-input"><button data-action="adjust" data-delta="1" aria-label="增加一张">${icon("plus")}</button></div><div class="choices">${[1, 2, 3, 4, 5, 6].map((i) => `<button data-action="pick" data-value="${i}" class="${i === draft.qty ? "picked" : ""}">${i}</button>`).join("")}</div><button class="primary wide" data-action="qty-ok">确定</button>`;
  } else {
    panel.innerHTML = `<label class="find">${icon("search")}<input id="station-input" placeholder="输入车站名，如广州南" autocomplete="off" aria-label="搜索车站"></label><div class="locations"></div>`;
    const source =
      key === "from"
        ? stations
        : stations.filter(
            (s) => s !== draft.from && findTrips(draft.from, s).length,
          );
    const all = [...new Set([...source, ...stations])];
    const update = () => {
      const search = $("#station-input", panel).value.trim();
      const matched = all.filter((x) => x.includes(search));
      $(".locations", panel).innerHTML = matched.length
        ? `${!search && key === "to" && source.length ? '<div class="note">优先显示从' + draft.from + "可直达的车站</div>" : ""}<div class="grid-stations">${matched.map((st) => `<button class="${draft[key] === st ? "picked" : ""}" data-action="pick" data-value="${st}">${st}</button>`).join("")}</div>`
        : '<div class="note">未找到该站，请换个站名</div>';
    };
    update();
    $("#station-input", panel).oninput = update;
  }
  btn.parentElement.append(panel);
  const edit = $("input", panel);
  if (edit) {
    edit.focus({ preventScroll: true });
    edit.select();
  }
}
function executeSearch() {
  const qtyInput = $("#qty-input");
  if (qtyInput) {
    if (!/^[0-9]{1,4}$/.test(qtyInput.value) || +qtyInput.value < 1)
      return toast("请输入有效张数");
    draft.qty = +qtyInput.value;
    showFields();
  }
  closePicker();
  if (draft.from === draft.to) {
    toast("出发地和目的地不能相同");
    return;
  }
  query = { ...draft };
  expanded = -1;
  availableOnly = false;
  save();
  showResults();
  const r = $("#results");
  r.classList.remove("fresh");
  void r.offsetWidth;
  r.classList.add("fresh");
}
function sortButton(key, title) {
  const active = key === sort;
  return `<button class="${active ? "sort-on" : ""}" data-action="sort" data-sort="${key}" aria-pressed="${active}">${title}<span class="sort-icon ${active && descending ? "desc" : ""}">${icon("up", 15)}</span></button>`;
}
function stationDetails(r) {
  return `<div class="track">${routes[r.t].stops.map(([name, time], i) => `<div class="stop ${i >= r.a && i <= r.b ? "in" : ""} ${i === r.a || i === r.b ? "endpoint" : ""}"><span>${name}</span><i></i><time>${clock(time)}</time></div>`).join("")}</div>`;
}
function showResults() {
  const { date, from, to, qty } = query;
  let rows = rail.results(date, from, to, sort);
  if (descending) rows.reverse();
  const valid = rows.filter((r) => r.left >= qty);
  const first = Math.min(...valid.map((r) => r.start)),
    fast = Math.min(...valid.map((r) => r.minutes));
  const allCount = rows.length;
  if (availableOnly) rows = valid;
  $("#results").innerHTML =
    `<div class="result-title"><h2>${routeTitle(from, to)}<span class="total">共 <b>${rows.length}</b> 趟列车</span></h2>
    <div class="sorting"><label class="check"><input type="checkbox" id="only" ${availableOnly ? "checked" : ""}>仅看有票</label><span class="vertical"></span>${sortButton("start", "出发时间")}${sortButton("minutes", "运行时长")}</div></div>
    ${
      rows.length
        ? `<div class="train-table"><div class="grid-trip table-header"><span>车次</span><span>出发时间</span><span>历时</span><span>到达时间</span><span>区间余票</span><span>票价</span><span>操作</span></div>
    ${rows
      .map((r) => {
        const noCapacity = r.capacity < qty,
          wait = r.left < qty,
          stops = r.b - r.a - 1;
        return `<article class="train-row"><div class="grid-trip trip-line">
        <div class="train-code"><div><strong>${r.number}</strong>${!wait && valid.length > 1 && r.start === first ? '<em class="early">最早出发</em>' : ""}${!wait && valid.length > 1 && r.minutes === fast ? '<em class="fast">用时最短</em>' : ""}</div><span>${icon("train", 15)}${r.number.startsWith("G") ? "高速动车" : r.number.startsWith("C") ? "城际动车" : "动车组"}</span></div>
        <div class="time"><strong>${clock(r.start)}</strong><span>${from}</span></div>
        <button class="way ${r.t === expanded ? "opened" : ""}" aria-label="${r.number} 经停站信息" aria-expanded="${r.t === expanded}" data-action="stops" data-t="${r.t}"><span>${duration(r.minutes)}</span><i class="route-line"></i><span>${stops ? `经停 ${stops} 站` : "直达"}${icon("down", 14)}</span></button>
        <div class="time"><strong>${clock(r.end)}</strong><span>${to}</span></div>
        <div class="seats ${r.left <= 5 ? "low" : ""} ${wait ? "short" : ""}"><span class="dot"></span>${!r.left ? "暂无余票" : `${r.left <= 5 ? "仅剩" : "余"} ${r.left} 张`}</div>
        <div class="price">${money(r.price)}</div>
        <button class="${wait ? "outline" : "primary"} buy" data-action="buy" data-t="${r.t}" aria-label="${noCapacity ? "容量不足" : wait ? "候补" : "预订"} ${r.number}">${noCapacity ? "调整张数" : wait ? "候补" : "预订"}</button>
      </div>${r.t === expanded ? stationDetails(r) : ""}</article>`;
      })
      .join("")}</div>`
        : empty(
            "train",
            allCount ? "暂无满足张数的余票" : "暂无直达车次",
            allCount
              ? "可查看全部车次，选择候补或减少购票张数。"
              : "当前仅提供样例线路，请更换出发地或目的地。",
            allCount ? "show-all" : "default",
            allCount ? "查看全部车次" : "查询广州南至长沙南",
          )
    }`;
  $("#only").onchange = (e) => {
    availableOnly = e.target.checked;
    showResults();
  };
}
function empty(ico, title, subtitle, action, label) {
  return `<div class="empty"><div>${icon(ico, 35)}</div><h3>${title}</h3><p>${subtitle}</p><button class="outline" data-action="${action}">${label}</button></div>`;
}
const labels = {
  active: "已出票",
  refunded: "已退票",
  pending: "候补中",
  converted: "已转单",
  cancelled: "已取消",
};
const asRecord = (item, wait) =>
  `${wait ? "H" : "T"}${item.date.replaceAll("-", "")}${String(item.id).padStart(4, "0")}`;
function showRecords() {
  const wait = screenName() === "waiting";
  const stats = rail.stats();
  const tabs = wait
    ? ["all", "pending", "converted", "cancelled"]
    : ["all", "active", "refunded"];
  const records = wait ? rail.waits : rail.orders;
  page.innerHTML = `<section class="small-hero"><div class="wrap"><h1>${wait ? "候补中心" : "我的订单"}</h1><p>${wait ? "同一乘车日按登记顺序处理，队首余票不足时后续申请继续等待。" : "管理当前演示中的车票，按手机号、订单号或车次查找。"}</p></div></section>
    <div class="wrap records">${
      wait
        ? `<div class="stats">${[
            ["累计登记", stats.total],
            ["候补中", stats.pending],
            ["已转单", stats.converted],
            ["已取消", stats.cancelled],
            ["转单率", stats.rate],
          ]
            .map(
              ([label, num]) =>
                `<div><span>${label}</span><strong>${num}</strong></div>`,
            )
            .join(
              "",
            )}<button data-action="demo" class="outline">${icon("play")}退票转单演示</button></div>`
        : ""
    }
    <div class="records-card"><div class="record-tools"><div class="tabs">${tabs.map((k) => `<button class="${k === activeTab ? "selected" : ""}" data-action="tab" data-tab="${k}">${labels[k] || "全部"} <small>${k === "all" ? records.length : records.filter((r) => r.state === k).length}</small></button>`).join("")}</div>
      <label class="find">${icon("search")}<input type="search" placeholder="手机号 / ${wait ? "候补号" : "订单号"} / 车次" aria-label="查找${wait ? "候补" : "订单"}" maxlength="24" value="${safe(filter)}" id="filter"></label></div>
      <div id="entries"></div></div></div>`;
  $("#filter").oninput = (e) => {
    filter = e.target.value;
    displayEntries();
  };
  displayEntries();
}
function displayEntries() {
  const wait = screenName() === "waiting";
  const items = wait ? rail.waits : rail.orders;
  const value = filter.replace(/\s/g, "").toUpperCase();
  const matches = items.filter(
    (r) =>
      (activeTab === "all" || r.state === activeTab) &&
      [r.phone, r.trip.number, asRecord(r, wait)].some((x) =>
        x.includes(value),
      ),
  );
  if (!wait) matches.reverse();
  $("#entries").innerHTML = matches.length
    ? matches
        .map((item) => {
          const { state, trip: r, qty, phone, id, date } = item;
          const pos =
            wait && state === "pending"
              ? rail.waits.filter(
                  (w) => w.date === date && w.id <= id && w.state === "pending",
                ).length
              : 0;
          return `<article class="record"><div class="topline"><span>${wait ? "候补" : "订单"}号：${asRecord(item, wait)}</span><span class="status ${state}">${labels[state]}${pos ? " · 当日第 " + pos + " 位" : ""}</span></div>
      <div class="summary"><div class="record-trip"><b>${r.number}</b>${routeTitle(r.from, r.to)}<small>${date} ${weekday(date)}　${clock(r.start)} – ${clock(r.end)}</small></div>
      <div class="contact">${mask(phone)}<small>${qty} 张${item.waitId ? " · 候补转单" : ""}</small></div>
      <div class="price">${money(qty * r.price)}</div>
      ${["active", "pending"].includes(state) ? `<button class="outline" data-action="release" data-id="${id}">${wait ? "取消候补" : "办理退票"}</button>` : state === "converted" ? `<button class="outline" data-action="related" data-id="${item.orderId}">查看订单</button>` : `<button class="outline" data-action="again" data-id="${id}">再次查询</button>`}</div></article>`;
        })
        .join("")
    : items.length
      ? empty(
          "search",
          "没有匹配的记录",
          "请切换状态或检查输入的号码。",
          "clear",
          "显示全部",
        )
      : empty(
          wait ? "clock" : "ticket",
          wait ? "还没有候补记录" : "还没有车票订单",
          wait
            ? "余票不够时可以直接登记候补，也可先体验转单演示。"
            : "查询车次，选择适合的出发时间。",
          wait ? "demo" : "home",
          wait ? "体验候补演示" : "查询车票",
        );
}
function dialog(title, html, cls = "") {
  closePicker();
  modal.className = cls;
  modal.innerHTML = `<div class="dialog-head"><h2 id="dialog-title">${title}</h2><button aria-label="关闭" data-action="close">${icon("close", 21)}</button></div><div class="dialog-body">${html}</div>`;
  if (!modal.open) modal.showModal();
  modal.scrollTop = 0;
}
function closeDialog() {
  if (modal.open) modal.close();
}
modal.addEventListener("click", (e) => {
  if (e.target !== modal) return;
  const r = modal.getBoundingClientRect();
  if (
    e.clientX < r.left ||
    e.clientX > r.right ||
    e.clientY < r.top ||
    e.clientY > r.bottom
  )
    closeDialog();
});
function stub(r, date) {
  return `<div class="stub"><div><b>${icon("train")} ${r.number}</b><span>${date} ${weekday(date)}</span></div><div class="journey"><div><strong>${clock(r.start)}</strong>${r.from}</div><div class="via">${duration(r.minutes)}<i class="route-line"></i></div><div><strong>${clock(r.end)}</strong>${r.to}</div></div></div>`;
}
function booking(t) {
  const r = rail
    .results(query.date, query.from, query.to)
    .find((x) => x.t === t);
  selected = r;
  stepQty = query.qty;
  dialog(
    "预订车票",
    `${stub(r, query.date)}<form id="order-form" novalidate><div class="form-line"><div>购票数量 <span class="subtle">余 ${r.left} 张</span></div>
   <div class="stepper"><button type="button" data-action="adjust" data-delta="-1" aria-label="减少购票数">${icon("minus")}</button><input type="text" id="book-qty" inputmode="numeric" maxlength="4" value="${stepQty}" aria-label="购票数量"><button type="button" data-action="adjust" data-delta="1" aria-label="增加购票数">${icon("plus")}</button></div></div>
   <label class="mobile">联系手机号<input id="mobile" autocomplete="off" type="tel" maxlength="11" value="${sampleMobile}" placeholder="11 位示例手机号"></label>
   <p class="subtle">示例号码可以直接使用，无需填写真实个人信息。</p><div class="notice" id="advice"></div>
   <div class="form-line amount"><span>模拟总价</span><b class="price" id="total-price"></b></div><p class="form-error" role="alert"></p><button type="submit" class="wide primary" id="submit-order"></button></form>`,
  );
  $("#book-qty").oninput = revise;
  $("#order-form").onsubmit = submitOrder;
  revise();
}
function revise() {
  const val = $("#book-qty").value;
  stepQty = /^\d{1,4}$/.test(val) ? Number(val) : 0;
  const invalid = stepQty < 1 || stepQty > selected.capacity;
  const wait = stepQty > selected.left;
  $("#total-price").innerHTML = invalid ? "—" : money(stepQty * selected.price);
  $("#advice").textContent = invalid
    ? `该区间最多承载 ${selected.capacity} 张，请调整数量。`
    : wait
      ? "余票不足，可以沿用本次信息登记候补。退票后按顺序整单兑现。"
      : "";
  $("#submit-order").textContent = invalid
    ? "请调整张数"
    : wait
      ? "确认候补"
      : "确认预订";
  $("#submit-order").disabled = invalid;
  $("#dialog-title").textContent = wait && !invalid ? "候补登记" : "预订车票";
}
function submitOrder(event) {
  event.preventDefault();
  revise();
  if ($("#submit-order").disabled) return;
  const r = selected,
    wait = stepQty > r.left,
    phone = $("#mobile").value;
  if (!/^\d{11}$/.test(phone)) {
    $(".form-error").textContent = "请填写 11 位数字组成的手机号。";
    $("#mobile").focus();
    return;
  }
  try {
    const item = rail.buy(query.date, r.t, r.a, r.b, stepQty, phone, wait);
    save();
    showResults();
    const msg = wait
      ? "登记成功后自动排队，只有整笔余票足够时才会转单。"
      : "已扣减所选区间的余票，本次模拟不会产生真实费用。";
    success(
      wait ? "候补登记成功" : "预订成功",
      `${asRecord(item, wait)}<br>${item.trip.number}　${query.from} → ${query.to}　${stepQty} 张<br>${msg}`,
      wait ? "waiting" : "orders",
      wait ? "查看候补" : "查看订单",
    );
  } catch (error) {
    $(".form-error").textContent = error.message;
  }
}
function success(title, message, target, btn) {
  dialog(
    "办理结果",
    `<div class="result"><div class="success-mark">${icon("check", 32)}</div><h2>${title}</h2><p>${message}</p></div><div class="btns"><button class="outline" data-action="close">完成</button><button class="primary" data-action="${target}">${btn}</button></div>`,
  );
}
function releasePrompt(id) {
  const wait = screenName() === "waiting",
    item = (wait ? rail.waits : rail.orders)[id - 1];
  actionTarget = { id, wait };
  dialog(
    wait ? "确认取消候补？" : "确认办理退票？",
    `${stub(item.trip, item.date)}<div class="form-line"><span>${mask(item.phone)}</span><strong>${item.qty} 张</strong></div><p class="subtle">${wait ? "取消后将失去当前排队位置。" : "本次整单退票，将归还对应区间的余票。"}系统会立即尝试为队首乘客订票。</p><div class="btns"><button class="outline" data-action="close">返回</button><button class="primary" data-action="confirm-release">${wait ? "确认取消候补" : "确认退票"}</button></div>`,
  );
}
function releaseItem() {
  const { id, wait } = actionTarget;
  const result = rail.release(id, wait);
  const item = (wait ? rail.waits : rail.orders)[id - 1];
  const count = rail.waits.filter(
    (w) => w.date === item.date && w.state === "pending",
  ).length;
  save();
  showRecords();
  success(
    wait ? "候补已取消" : "退票成功",
    `本轮已转单 ${result.converted.length} 笔，当日仍有 ${count} 笔候补。<br>${result.error ? "候补暂停：" + result.error : count ? "队首余票不足，后续申请继续等待。" : "当日候补队列已清空。"}`,
    "waiting",
    "候补中心",
  );
}
function demo(start) {
  if (start) {
    const day = dates[1],
      session = new RailSession();
    const tr = findTrips("韶关", "郴州西").find((r) => r.number === "G6154");
    const buy = (n, qty, wait = false) =>
      session.buy(day, tr.t, tr.a, tr.b, qty, "1380000000" + n, wait);
    buy(1, 16);
    buy(2, 16);
    buy(3, 32, true);
    buy(4, 1, true);
    tour = { day, session, tr, step: 0 };
  } else if (tour.step < 2) {
    tour.session.release(++tour.step);
  }
  const { session, tr, day, step } = tour;
  const messages = [
    "两笔订单各买了 16 张。此时余票为 0，另有两位旅客依次候补 32 张和 1 张。",
    "刚退回 16 张。队首需要 32 张，所以即使第二位只要 1 张，也不能跳过队首。",
    "又退回 16 张，队首的 32 张申请自动生成订单。区间余票回到 0，第二位继续等候。",
  ];
  dialog(
    "退票与候补演示",
    `<div class="demo-route">${routeTitle("韶关", "郴州西")}<b>G6154</b><small>共 32 张</small></div>
   <div class="rail-steps">${["售罄登记", "第一次退票", "第二次退票"].map((s, i) => `<span class="${step >= i ? "reached" : ""}">${i + 1}　${s}</span>`).join("")}</div>
   <div class="stats">${[
     ["区间余票", session.seats(day, tr) + " 张"],
     ["候补中", session.stats().pending + " 笔"],
     ["已转单", session.stats().converted + " 笔"],
     ["转单率", session.stats().rate],
   ]
     .map(([l, n]) => `<div><span>${l}</span><strong>${n}</strong></div>`)
     .join("")}</div>
   <div class="demo-waits">${session.waits.map((w) => `<div><span>候补 ${w.id}</span><span>尾号 ${w.phone.slice(-4)}</span><b>${w.qty} 张</b><span class="status ${w.state}">${w.orderId ? "已转为订单 " + w.orderId : "等待中"}</span></div>`).join("")}</div>
   <div class="notice blue">${messages[step]}</div><p class="subtle">独立演示，不影响你的订单与候补。</p><div class="btns"><button class="outline" data-action="${step === 2 ? "close" : "demo"}">${step === 2 ? "完成" : "重新开始"}</button><button class="primary" data-action="${step === 2 ? "demo" : "next"}">${step === 2 ? "再演示一次" : `退回第 ${step + 1} 笔订单 · 16 张`}</button></div>`,
    "tour",
  );
}
function profile() {
  dialog(
    "体验旅客",
    `<p class="note">当前为本地模拟模式。可使用订单页筛选不同手机号的记录，无需注册或登录。</p><div class="profile-menu">${[
      ["orders", "ticket", "我的订单"],
      ["waiting", "clock", "候补中心"],
      ["help", "info", "使用说明"],
      ["reset", "reset", "重置本次模拟"],
    ]
      .map(
        ([a, i, l]) =>
          `<button data-action="${a}">${icon(i)}${l}${icon("right")}</button>`,
      )
      .join("")}</div>`,
  );
}
function help() {
  dialog(
    "使用说明",
    `<div class="help"><h3>怎么购票？</h3><p>选择出发地、目的地、乘车日期和张数，点击“查询车票”。点击经停站查看完整线路，预订时可以直接使用示例手机号。</p><h3>怎么体验候补？</h3><p>查广州南到长沙南，用 G6154 买完 2 张票，再登记 1 张候补。到“我的订单”退票，回到“候补中心”查看自动转单结果。也可试试独立演示。</p><h3>这些车票是真的吗？</h3><p>这是一套课程模拟系统，不连接铁路售票平台。10 趟样例车次每日重复，票价按时长估算，不区分席别。每个日期独立计算库存和候补，队首优先。记录仅在本标签页内使用，次日重新打开会重置。</p></div><button class="primary wide" data-action="demo">体验候补演示</button>`,
  );
}
const actions = {
  picker: openPicker,
  pick: (b) => {
    const k = b.closest(".popover").dataset.key;
    draft[k] = k === "qty" ? +b.dataset.value : b.dataset.value;
    showFields();
  },
  adjust: (b) => {
    const field = b.closest(".stepper").querySelector("input");
    field.value = Math.min(
      9999,
      Math.max(1, (parseInt(field.value, 10) || 0) + Number(b.dataset.delta)),
    );
    if (field.id === "book-qty") revise();
  },
  "qty-ok": () => {
    const v = $("#qty-input").value;
    if (!/^\d{1,4}$/.test(v) || +v < 1)
      return toast("张数应为 1 到 9999 的整数");
    draft.qty = +v;
    showFields();
  },
  swap: () => {
    [draft.from, draft.to] = [draft.to, draft.from];
    showFields();
  },
  quick: (b) => {
    [draft.from, draft.to] = popular[+b.dataset.i];
    showFields();
    executeSearch();
  },
  search: executeSearch,
  default: () => {
    draft = { ...query, from: "广州南", to: "长沙南", qty: 2 };
    showFields();
    executeSearch();
  },
  sort: (b) => {
    const k = b.dataset.sort;
    descending = k === sort ? !descending : false;
    sort = k;
    showResults();
  },
  "show-all": () => {
    availableOnly = false;
    showResults();
  },
  stops: (b) => {
    const k = +b.dataset.t;
    expanded = expanded === k ? -1 : k;
    showResults();
  },
  buy: (b) => booking(+b.dataset.t),
  close: closeDialog,
  home: () => go("search"),
  orders: () => go("orders"),
  waiting: () => go("waiting"),
  tab: (b) => {
    activeTab = b.dataset.tab;
    showRecords();
  },
  clear: () => {
    activeTab = "all";
    filter = "";
    showRecords();
  },
  release: (b) => releasePrompt(+b.dataset.id),
  "confirm-release": releaseItem,
  related: (b) => {
    orderToShow = asRecord(rail.orders[+b.dataset.id - 1], false);
    go("orders");
  },
  again: (b) => {
    const item = (screenName() === "orders" ? rail.orders : rail.waits)[
      +b.dataset.id - 1
    ];
    query = {
      from: item.trip.from,
      to: item.trip.to,
      qty: item.qty,
      date: item.date,
    };
    draft = { ...query };
    expanded = -1;
    availableOnly = false;
    go("search");
  },
  demo: () => demo(true),
  next: () => demo(false),
  profile,
  help,
  reset: () =>
    dialog(
      "确认重置模拟数据？",
      '<p class="note">将清空本标签页的模拟订单与候补，并恢复每个区间的初始余票。</p><div class="btns"><button class="outline" data-action="close">返回</button><button class="primary" data-action="confirm-reset">确认重置</button></div>',
    ),
  "confirm-reset": () => {
    rail = new RailSession();
    query = { from: "广州南", to: "长沙南", qty: 2, date: dates[1] };
    draft = { ...query };
    expanded = -1;
    sort = "start";
    availableOnly = descending = false;
    save();
    go("search");
    toast("已恢复初始余票");
  },
};
document.addEventListener("click", (e) => {
  const b = e.target.closest("[data-action]");
  if (
    !e.target.closest(".popover") &&
    !["picker", "search"].includes(b?.dataset.action)
  )
    closePicker();
  if (b && !b.disabled) actions[b.dataset.action]?.(b);
});
document.addEventListener("keydown", (e) => {
  if (e.key === "Escape") closePicker();
  if (e.key === "Enter" && !e.isComposing) {
    if (e.target.id === "station-input") $(".grid-stations button")?.click();
    if (e.target.id === "qty-input") actions["qty-ok"]();
  }
});
render();
