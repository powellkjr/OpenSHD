import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';

const binary = new WebAssembly.Module(readFileSync(new URL(
  '../wokwi-chips/openshd-imu.chip.wasm', import.meta.url,
)));

function fixture() {
  const memory = new WebAssembly.Memory({ initial: 12 });
  const view = () => new DataView(memory.buffer);
  const u32 = offset => view().getUint32(offset, true);
  const timers = [], buses = new Map(), attrs = [];
  const frame = new Uint8Array(160 * 112 * 4);
  const decoder = new TextDecoder();
  let now = 0;
  const call = (fn, ...args) => instance.exports.__indirect_function_table.get(fn)(...args);
  const instance = new WebAssembly.Instance(binary, { env: {
    memory,
    attrInit(offset, value) {
      const bytes = new Uint8Array(memory.buffer);
      return attrs.push({name: decoder.decode(bytes.subarray(offset, bytes.indexOf(0, offset))), value}) - 1;
    },
    attrRead(index) { return attrs[index].value; },
    pinInit() { return 1; },
    i2cInit(offset) {
      buses.set(u32(offset + 4), { user: u32(offset), connect: u32(offset + 16),
        read: u32(offset + 20), write: u32(offset + 24) });
      return buses.size;
    },
    timerInit(offset) {
      return timers.push({user: u32(offset), callback: u32(offset + 4)}) - 1;
    },
    timerStart(index, period) { Object.assign(timers[index], { period, due: now + period }); },
    framebufferInit(width, height) {
      view().setUint32(width, 160, true);
      view().setUint32(height, 112, true);
      return 1;
    },
    bufferWrite(_id, offset, pointer, count) {
      frame.set(new Uint8Array(memory.buffer, pointer, count), offset);
    }
  } });
  assert.equal(instance.exports.__wokwi_api_version_1(), 1);
  instance.exports.chipInit();

  const connect = (address, read = false) => {
    const bus = buses.get(address);
    return bus && Boolean(call(bus.connect, bus.user, address, Number(read)));
  };
  function write(address, reg, ...values) {
    const bus = buses.get(address);
    assert.ok(connect(address));
    for (const byte of [reg, ...values]) assert.ok(call(bus.write, bus.user, byte));
  }
  function read(address, reg, count = 1) {
    write(address, reg);
    assert.ok(connect(address, true));
    const bus = buses.get(address);
    return Array.from({length: count}, () => call(bus.read, bus.user));
  }
  function advance(ms) {
    const end = now + ms * 1000;
    while (true) {
      const timer = timers.reduce((first, next) => first.due <= next.due ? first : next);
      if (timer.due > end) break;
      now = timer.due;
      timer.due += timer.period;
      call(timer.callback, timer.user);
    }
    now = end;
  }
  function configure() {
    write(0x6a, 0x12, 0x44);
    write(0x6a, 0x10, 0x48, 0x40);
    write(0x1c, 0x0b, 0x08);
    write(0x1c, 0x0a, 0xc5);
    advance(20);
  }
  const set = (name, value) => { attrs.find(attribute => attribute.name === name).value = value; };
  const axes = (address, reg) => {
    const bytes = Uint8Array.from(read(address, reg, 6));
    const data = new DataView(bytes.buffer);
    return [0, 2, 4].map(i => data.getInt16(i, true));
  };
  return { connect, configure, advance, set, read, axes, frame };
}

test('the two targets return independent ID, status and signed vectors', () => {
  const chip = fixture();
  assert.deepEqual(chip.read(0x6a, 0x0f), [0x6a]);
  assert.deepEqual(chip.read(0x1c, 0x00), [0x80]);
  assert.deepEqual(chip.read(0x1c, 0x09), [0]);
  chip.configure();
  assert.deepEqual(chip.read(0x6a, 0x1e), [3]);
  assert.deepEqual(chip.axes(0x6a, 0x22), [0, 0, 0]);
  assert.deepEqual(chip.axes(0x6a, 0x28), [0, 0, 8197]);
  assert.deepEqual(chip.axes(0x1c, 0x01), [0, 1313, -1050]);
  chip.set('heading', 90);
  chip.advance(20);
  assert.ok(chip.axes(0x6a, 0x22)[2] < 0);
  chip.advance(1000);
  assert.deepEqual(chip.axes(0x1c, 0x01).map(value => Math.round(value / 10) * 10), [-1310, 0, -1050]);
  chip.set('pitch', 135);
  chip.advance(600);
  assert.ok(chip.axes(0x6a, 0x28).slice(1).every(value => value > 5700 && value < 5900));
});

test('faults isolate the addresses and distinguish interference from overflow', () => {
  const chip = fixture();
  chip.configure();
  const original = chip.frame.slice();
  chip.set('fault', 1);
  chip.advance(40);
  assert.ok(chip.axes(0x1c, 0x01)[1] > 6000);
  assert.notDeepEqual(chip.frame, original);
  chip.set('fault', 2);
  chip.advance(20);
  assert.ok(chip.connect(0x6a));
  assert.equal(chip.connect(0x1c), false);
  chip.set('fault', 3);
  chip.advance(20);
  assert.ok(chip.connect(0x1c));
  assert.equal(chip.connect(0x6a), false);
  chip.set('fault', 4);
  chip.advance(20);
  assert.deepEqual(chip.read(0x1c, 0x09), [3]);
});

test('double tap and fall-like modes publish distinct acceleration pulses', () => {
  const chip = fixture();
  chip.configure();
  chip.set('scenario', 4);
  chip.advance(130);
  assert.ok(chip.axes(0x6a, 0x28)[2] > 24000);
  chip.advance(80);
  assert.ok(chip.axes(0x6a, 0x28)[2] < 8500);
  chip.advance(110);
  assert.ok(chip.axes(0x6a, 0x28)[2] > 24000);
  chip.set('scenario', 5);
  chip.advance(150);
  assert.ok(chip.axes(0x6a, 0x28)[2] < 1100);
  chip.advance(180);
  assert.ok(chip.axes(0x6a, 0x28)[2] > 26000);
});
