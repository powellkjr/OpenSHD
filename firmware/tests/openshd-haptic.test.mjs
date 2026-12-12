import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';

const binary = new WebAssembly.Module(readFileSync(new URL(
  '../wokwi-chips/openshd-haptic.chip.wasm', import.meta.url,
)));
const width = 236, height = 148;
const colors = [[155, 168, 177], [121, 209, 176], [249, 194, 94], [255, 124, 93]];

function createChip(rpm = 12000) {
  const memory = new WebAssembly.Memory({ initial: 12 });
  const dataView = () => new DataView(memory.buffer);
  const u32 = offset => dataView().getUint32(offset, true);
  const nameAt = offset => {
    const bytes = new Uint8Array(memory.buffer);
    return new TextDecoder().decode(bytes.subarray(offset, bytes.indexOf(0, offset)));
  };
  const pins = [], timers = [];
  const frame = new Uint8Array(width * height * 4);
  let bus, now = 0, frames = 0;
  const call = (fn, ...args) => instance.exports.__indirect_function_table.get(fn)(...args);
  const instance = new WebAssembly.Instance(binary, { env: {
    memory,
    framebufferInit(w, h) {
      dataView().setUint32(w, width, true);
      dataView().setUint32(h, height, true);
      return 1;
    },
    attrInit(name, value) {
      assert.equal(nameAt(name), 'ratedRpm');
      assert.equal(value, 12000);
      return 1;
    },
    attrRead() { return rpm; },
    pinInit(name) { return pins.push(nameAt(name)) - 1; },
    i2cInit(options) {
      assert.equal(u32(options + 4), 0x5a);
      assert.equal(pins[u32(options + 8)], 'SCL');
      assert.equal(pins[u32(options + 12)], 'SDA');
      bus = { user: u32(options), connect: u32(options + 16), read: u32(options + 20), write: u32(options + 24) };
      return 1;
    },
    timerInit(options) {
      return timers.push({ user: u32(options), callback: u32(options + 4), due: Infinity }) - 1;
    },
    timerStart(timer, micros, repeat) {
      timers[timer].step = repeat ? micros : Infinity;
      timers[timer].due = now + micros;
    },
    bufferWrite(id, offset, pointer, length) {
      assert.equal(id, 1);
      frame.set(new Uint8Array(memory.buffer, pointer, length), offset);
      frames++;
    }
  } });
  assert.equal(instance.exports.__wokwi_api_version_1(), 1);
  instance.exports.chipInit();

  function advance(ms) {
    const end = now + ms * 1000;
    for (;;) {
      const timer = timers.reduce((a, b) => a.due <= b.due ? a : b);
      if (timer.due > end) break;
      now = timer.due;
      timer.due += timer.step;
      call(timer.callback, timer.user);
    }
    now = end;
  }

  function connect(address, read = false) {
    return Boolean(call(bus.connect, bus.user, address, Number(read)));
  }

  function write(reg, ...bytes) {
    assert.ok(connect(0x5a));
    for (const byte of [reg, ...bytes]) assert.ok(call(bus.write, bus.user, byte));
  }

  function read(reg, count = 1) {
    write(reg);
    assert.ok(connect(0x5a, true));
    return Array.from({ length: count }, () => call(bus.read, bus.user));
  }

  function play(...sequence) {
    write(0x01, 0x00);
    write(0x04, ...sequence, 0);
    write(0x0c, 1);
  }

  function unsignedRtp(value) {
    write(0x1c, 0x75, 0xa8);
    write(0x02, value);
    write(0x01, 5);
  }

  function level() {
    const start = (136 * width + 110) * 4;
    const pixel = [...frame.subarray(start, start + 3)];
    const stage = colors.findIndex(color => color.every((channel, i) => channel === pixel[i]));
    assert.notEqual(stage, -1, `Unexpected status color ${pixel}`);
    return stage;
  }

  function intensity() {
    const color = colors[level()];
    let active = 0;
    for (let x = 165; x < 205; x++) {
      const offset = (136 * width + x) * 4;
      if (color.every((channel, i) => channel === frame[offset + i])) active++;
    }
    return active;
  }

  return { connect, advance, write, read, play, unsignedRtp, level, intensity, frames: () => frames,
    frame: () => frame.slice() };
}

test('uses address 0x5A, supports repeated-start reads, and resets correctly', () => {
  const chip = createChip();
  assert.ok(!chip.connect(0x59));
  assert.ok(chip.connect(0x5a));
  assert.deepEqual(chip.read(0x00, 5), [0xe0, 0x40, 0, 1, 1]);
  assert.deepEqual(chip.read(0x16, 6), [0x3e, 0x8c, 0x0c, 0x6c, 0x36, 0x93]);
  chip.write(0x00, 0);
  assert.deepEqual(chip.read(0x00), [0xe0]);
  chip.write(0x03, 1, 17, 19, 0);
  assert.deepEqual(chip.read(0x03, 4), [1, 17, 19, 0]);
  chip.write(0x16, 0x39, 0x89);
  assert.deepEqual(chip.read(0x16, 2), [0x39, 0x89]);
  assert.deepEqual(chip.read(0xfe, 2), [0, 0]);
  chip.write(0x01, 0x80);
  assert.deepEqual(chip.read(0x00, 5), [0xe0, 0x40, 0, 1, 1]);
});

test('plays click, double click, and a heartbeat sequence with GO self-clearing', () => {
  const chip = createChip();
  chip.play(1);
  assert.deepEqual(chip.read(0x0c), [1]);
  chip.advance(38);
  assert.ok(chip.level() > 0);
  chip.advance(250);
  assert.deepEqual(chip.read(0x0c), [0]);
  assert.equal(chip.level(), 0);

  chip.play(10);
  chip.advance(75);
  const first = chip.level();
  chip.advance(66);
  const gap = chip.level();
  chip.advance(67);
  assert.ok(first > gap && chip.level() > gap);
  chip.advance(300);
  assert.deepEqual(chip.read(0x0c), [0]);

  chip.play(1, 0x87, 2);
  chip.advance(110);
  const heartbeatGap = chip.intensity();
  assert.deepEqual(chip.read(0x0c), [1], 'GO stays high during a sequencer wait');
  chip.advance(63);
  assert.ok(chip.intensity() > heartbeatGap);
  chip.advance(300);
  assert.equal(chip.level(), 0);
});

test('holds a long buzz until STOP and renders ramps and alerts', () => {
  const chip = createChip();
  chip.play(118);
  chip.advance(2000);
  assert.deepEqual(chip.read(0x0c), [1]);
  assert.equal(chip.level(), 3);
  chip.write(0x0c, 0);
  chip.advance(220);
  assert.deepEqual(chip.read(0x0c), [0]);
  assert.equal(chip.level(), 0);

  chip.play(82);
  chip.advance(155);
  const rising = chip.level();
  chip.advance(440);
  assert.ok(chip.level() > rising);
  chip.advance(300);
  chip.play(70);
  chip.advance(220);
  const falling = chip.level();
  chip.advance(390);
  assert.ok(chip.level() < falling);
  chip.advance(250);
  chip.play(15);
  chip.advance(150);
  const alertPeak = chip.level();
  chip.advance(85);
  assert.ok(chip.level() < alertPeak);
  chip.advance(123);
  assert.ok(chip.level() > 0);
});

test('RTP updates without GO, distinguishes four states, and brakes ahead of coast', () => {
  const chip = createChip();
  assert.equal(chip.level(), 0);
  for (const [value, expected] of [[64, 1], [128, 2], [255, 3]]) {
    chip.unsignedRtp(value);
    chip.advance(400);
    assert.deepEqual(chip.read(0x01, 2), [5, value]);
    assert.deepEqual(chip.read(0x0c), [0]);
    assert.equal(chip.level(), expected);
  }
  const before = chip.frame();
  const frames = chip.frames();
  chip.advance(101);
  assert.equal(chip.frames() - frames, 3);
  assert.notDeepEqual(chip.frame(), before, 'the housing, rotor and waves move');

  const coasting = createChip();
  coasting.unsignedRtp(255);
  coasting.advance(400);
  coasting.write(0x01, 0x45);
  chip.write(0x02, 0);
  chip.advance(65);
  coasting.advance(65);
  assert.ok(chip.level() < coasting.level());
  chip.advance(220);
  assert.equal(chip.level(), 0);

  chip.write(0x1d, 0xa0);
  chip.write(0x02, 0x7f);
  chip.advance(350);
  assert.equal(chip.level(), 3);
  chip.write(0x02, 0x81);
  chip.advance(160);
  assert.equal(chip.level(), 0);
});

test('rated RPM changes the visualization at the same drive level', () => {
  const fast = createChip(), slow = createChip(6000);
  for (const chip of [fast, slow]) {
    chip.unsignedRtp(255);
    chip.advance(500);
  }
  assert.equal(fast.level(), 3);
  assert.equal(slow.level(), 2);
  assert.notDeepEqual(fast.frame(), slow.frame());
});
