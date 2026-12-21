// 用与浏览器相同的 WebAssembly 和会话代码验证离线产物。
const assert = require('node:assert/strict');
const { webcrypto } = require('node:crypto');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { TextEncoder } = require('node:util');
const { createContext, runInContext } = require('node:vm');

const webDir = join(__dirname, '..', 'web');
const read = (name) => readFileSync(join(webDir, name), 'utf8').replace(/\r\n/g, '\n');
const scripts = [...read('yuntu-rail.html').matchAll(/<script>\s*([\s\S]*?)<\/script>/g)];
assert.equal(scripts.length, 3, '网页应包含三个内嵌脚本');
const names = ['engine.js', 'store.js', 'main.js'];
names.forEach((name, index) => {
  assert.equal(scripts[index][1].trim(), read(name).trim(), `${name} 已改动，请重新打包网页`);
});

const context = createContext({
  atob: (value) => Buffer.from(value, 'base64').toString('latin1'),
  crypto: webcrypto,
  TextEncoder,
});
runInContext(scripts.slice(0, 2).map((match) => match[1]).join('\n'), context);
const { RailSession, findTrips } = runInContext('({ RailSession, findTrips })', context);
const date = '2026-12-21';
const trip = findTrips('韶关', '郴州西').find((entry) => entry.number === 'G6154');
assert.equal(trip.capacity, 32);

function fixture() {
  const rail = new RailSession();
  const book = (qty, suffix, wait = false) =>
    rail.buy(date, trip.t, trip.a, trip.b, qty, '1380000000' + suffix, wait);
  const first = book(16, 1);
  const second = book(16, 2);
  const head = book(32, 3, true);
  const tail = book(1, 4, true);
  return { rail, first, second, head, tail };
}

function testRefundAndReplay() {
  const { rail, first, second, head, tail } = fixture();
  assert.equal(rail.seats(date, trip), 0);
  assert.equal(rail.seats('2026-12-22', trip), 32);
  assert.equal(rail.release(first.id).converted.length, 0);
  assert.equal(rail.seats(date, trip), 16);
  assert.equal(rail.day(date).pending(), 2);
  assert.equal(tail.state, 'pending');
  assert.throws(() => rail.release(first.id), /已处理/);
  assert.equal(rail.seats(date, trip), 16);
  const result = rail.release(second.id);
  assert.equal(result.converted.length, 1);
  assert.equal(result.converted[0], head);
  assert.equal(rail.day(date).pending(), 1);
  assert.equal(rail.seats(date, trip), 0);
  assert.equal(rail.orders[head.orderId - 1].qty, 32);
  assert.equal(tail.state, 'pending');
  assert.equal(rail.stats().rate, '50%');
  const replayed = RailSession.restore(rail.history);
  assert.equal(replayed.day(date).pending(), 1);
  assert.equal(replayed.stats().converted, 1);
  assert.equal(replayed.seats(date, trip), 0);
}

function testCancelHead() {
  const { rail, first, head, tail } = fixture();
  rail.release(first.id);
  const result = rail.release(head.id, true);
  assert.equal(result.converted.length, 1);
  assert.equal(result.converted[0], tail);
  assert.equal(head.state, 'cancelled');
  assert.equal(rail.seats(date, trip), 15);
  assert.equal(rail.day(date).pending(), 0);
  assert.equal(rail.stats().cancelled, 1);
}

function testInvalidRequests() {
  const rail = new RailSession();
  const args = [date, trip.t, trip.a, trip.b];
  const mobile = '13800000001';
  assert.throws(() => rail.buy(...args, 1, 'bad'), /手机号/);
  assert.throws(() => rail.buy(...args, 33, mobile), /区间容量/);
  assert.throws(() => rail.buy(...args, 1, mobile, true), /直接预订/);
  assert.equal(rail.orders.length, 0);
  assert.equal(rail.waits.length, 0);
  assert.equal(rail.seats(date, trip), 32);
}

testRefundAndReplay();
testCancelHead();
testInvalidRequests();
