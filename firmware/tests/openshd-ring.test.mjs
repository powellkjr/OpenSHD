import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';

const binary = new WebAssembly.Module(readFileSync(new URL(
  '../wokwi-chips/openshd-ring.chip.wasm', import.meta.url,
)));
const driver = readFileSync(new URL('../main/board.cpp', import.meta.url), 'utf8');
const board = readFileSync(new URL('../main/board.hpp', import.meta.url), 'utf8');
const frequency = Number(driver.match(/channel\.resolution_hz = (\d+)/)[1]);
const waveforms = [0, 1].map(bit => {
  const [, high, low] = driver.match(new RegExp(
    `encoder\\.bit${bit} = \\{\\.duration0 = (\\d+), \\.level0 = 1, \\.duration1 = (\\d+), \\.level1 = 0`,
  ));
  return [Number(high) * 1e9 / frequency, Number(low) * 1e9 / frequency];
});
const frameInterval = Number(driver.match(/now - last_draw_ < (\d+)/)[1]) * 1e6;
const size = 192;
const off = [0, 0, 0];
const red = [255, 0, 0];
const blue = [0, 0, 255];

function ringChip(initial = {}) {
  const memory = new WebAssembly.Memory({ initial: 16 });
  const view = () => new DataView(memory.buffer);
  const u32 = offset => view().getUint32(offset, true);
  const string = offset => {
    const bytes = new Uint8Array(memory.buffer);
    return new TextDecoder().decode(bytes.subarray(offset, bytes.indexOf(0, offset)));
  };
  const framebuffer = new Uint8Array(size * size * 4);
  const attrs = [], pins = [], timers = [];
  const values = { ...initial };
  let watch, now = 0, writes = 0;
  const call = (callback, ...args) => instance.exports.__indirect_function_table.get(callback)(...args);

  const instance = new WebAssembly.Instance(binary, { env: {
    memory,
    framebufferInit(width, height) {
      view().setUint32(width, size, true);
      view().setUint32(height, size, true);
      return 1;
    },
    attrInit(name, defaultValue) {
      const key = string(name);
      values[key] ??= defaultValue;
      return attrs.push(key) - 1;
    },
    attrRead(id) { return values[attrs[id]]; },
    pinInit(name) { return pins.push(string(name)) - 1; },
    pinWatch(pin, options) {
      assert.equal(pins[pin], 'DIN');
      assert.equal(u32(options + 4), 3); // Both edges.
      watch = { pin, user: u32(options), callback: u32(options + 8) };
      return 1;
    },
    timerInit(options) {
      return timers.push({ user: u32(options), callback: u32(options + 4), due: Infinity }) - 1;
    },
    timerStart(id, micros, repeat) {
      timers[id].period = repeat ? micros * 1000 : Infinity;
      timers[id].due = now + micros * 1000;
    },
    getSimNanos() { return now; },
    bufferWrite(id, offset, data, length) {
      assert.equal(id, 1);
      framebuffer.set(new Uint8Array(memory.buffer, data, length), offset);
      writes++;
    },
  } });
  assert.equal(instance.exports.__wokwi_api_version_1(), 1);
  instance.exports.chipInit();

  function advanceTo(time) {
    assert.ok(time >= now);
    for (;;) {
      const timer = timers.reduce((earliest, next) => next.due < earliest.due ? next : earliest);
      if (timer.due > time) break;
      now = timer.due;
      timer.due += timer.period;
      call(timer.callback, timer.user);
    }
    now = time;
  }

  function send(colors, corrupt = false) {
    let fallingEdge = now;
    for (const [r, g, b] of colors) {
      for (const channel of [g, r, b]) {
        for (let bit = 7; bit >= 0; bit--) {
          const [high, low] = corrupt ? [80, 1120] : waveforms[channel >> bit & 1];
          call(watch.callback, watch.user, watch.pin, 1);
          advanceTo(now + high);
          call(watch.callback, watch.user, watch.pin, 0);
          fallingEdge = now;
          advanceTo(now + low);
        }
      }
    }
    return fallingEdge;
  }

  function sample(angle, radius = 72) {
    const radians = angle * Math.PI / 180;
    const x = Math.floor(size / 2 + radius * Math.sin(radians));
    const y = Math.floor(size / 2 - radius * Math.cos(radians));
    return [...framebuffer.slice((y * size + x) * 4, (y * size + x) * 4 + 4)];
  }

  return {
    send, advanceTo, sample,
    advance: ns => advanceTo(now + ns),
    configure: changes => { Object.assign(values, changes); advanceTo(now + 40e6); },
    writes: () => writes,
  };
}

const pattern = (count, pixel = () => off) => Array.from({ length: count }, (_, i) => pixel(i));
const rgb = pixel => pixel.slice(0, 3);
const atLed = (ring, i) => rgb(ring.sample(i * 360 / 16));
// On an even-size raster, an ideal LED center can fall between framebuffer pixels.
const nearRgb = (actual, expected) => assert.ok(expected.every((channel, i) => Math.abs(actual[i] - channel) <= 8),
  `expected ${expected} at the LED center, sampled ${actual}`);

test('decodes the existing ESP-IDF GPIO11 waveforms and latches GRB after reset', () => {
  assert.match(board, /ring_data = GPIO_NUM_11/);
  assert.match(driver, /encoder\.flags\.msb_first = 1/);
  assert.deepEqual(waveforms, [[400, 800], [800, 400]]);
  assert.equal(frameInterval, 20e6);
  const ring = ringChip();
  const color = [211, 32, 143];
  const end = ring.send(pattern(16, () => color));
  ring.advanceTo(end + 49_999);
  assert.deepEqual(rgb(ring.sample(0)), off);
  ring.advanceTo(end + 51_000);
  for (let degrees = 0; degrees < 360; degrees += 7) {
    assert.deepEqual(ring.sample(degrees), [...color, 255]);
  }
  assert.equal(ring.sample(0, 0)[3], 0);
  assert.equal(ring.sample(0, 91)[3], 0);

  const writes = ring.writes();
  ring.send(pattern(16, () => color));
  ring.advance(frameInterval);
  assert.equal(ring.writes(), writes, 'unchanged frames need no redraw');
  ring.send(pattern(16, () => red), true);
  ring.advance(frameInterval);
  assert.deepEqual(rgb(ring.sample(0)), color, 'malformed frames preserve the latched colors');
});

test('centers single LEDs and interpolates contrasting neighbors through the seam', () => {
  const ring = ringChip();
  ring.send(pattern(16, i => i === 0 ? red : off));
  ring.advance(frameInterval);
  nearRgb(rgb(ring.sample(0)), red);
  nearRgb(rgb(ring.sample(22.5)), off);
  const before = ring.sample(-11.25)[0];
  const after = ring.sample(11.25)[0];
  assert.ok(before >= 110 && before <= 145 && Math.abs(before - after) <= 10, [before, after]);

  ring.send(pattern(16, i => i === 0 ? red : i === 1 || i === 15 ? blue : off));
  ring.advance(frameInterval);
  for (const angle of [-11.25, 11.25]) {
    const [r, g, b] = ring.sample(angle);
    assert.equal(g, 0);
    assert.ok(Math.abs(r - b) < 30 && r + b >= 254, [angle, r, b]);
  }
});

test('switches raw, segment and diffuser rendering, including diffusion and orientation controls', () => {
  const ring = ringChip();
  ring.send(pattern(16, i => i === 0 ? red : i === 1 ? blue : off));
  ring.advance(frameInterval);
  const fullBlend = ring.sample(8)[2];
  assert.ok(fullBlend > 60);
  ring.configure({ diffusion: 50 });
  assert.ok(ring.sample(8)[2] < fullBlend - 20);
  ring.configure({ diffusion: 0 });
  assert.deepEqual(ring.sample(8), [...red, 255]);
  assert.deepEqual(ring.sample(15), [...blue, 255]);
  ring.configure({ mode: 1, diffusion: 100 });
  assert.deepEqual(ring.sample(8), [...red, 255]);
  ring.configure({ mode: 0 });
  assert.deepEqual(ring.sample(0), [...red, 255]);
  assert.equal(ring.sample(11.25)[3], 0);

  ring.configure({ mode: 2, rotation: 90, clockwise: 0, ledCount: 8, innerDiameter: 80, outerDiameter: 144 });
  nearRgb(rgb(ring.sample(90, 56)), red);
  nearRgb(rgb(ring.sample(45, 56)), blue);
  assert.equal(ring.sample(90, 38)[3], 0);
  assert.equal(ring.sample(90, 74)[3], 0);
});

test('tracks rotating comets, progressive fills and brightness at ESP-IDF frame cadence', () => {
  const ring = ringChip();
  const comet = [255, 112, 42];
  for (let head = 0; head < 16; head++) {
    ring.send(pattern(16, i => [0, comet[(head - i + 16) % 16] ?? 0, 0]));
    ring.advance(frameInterval);
    nearRgb(atLed(ring, head), [0, 255, 0]);
    nearRgb(atLed(ring, (head + 15) % 16), [0, 112, 0]);
    nearRgb(atLed(ring, (head + 1) % 16), off);
  }
  for (let lit = 0; lit <= 16; lit++) {
    ring.send(pattern(16, i => i < lit ? red : off));
    ring.advance(frameInterval);
    const actual = pattern(16, i => atLed(ring, i)).filter(([r]) => r > 240);
    assert.equal(actual.length, lit);
  }
  for (const brightness of [0, 1, 36, 92, 180, 255]) {
    ring.send(pattern(16, () => [brightness, brightness, brightness]));
    ring.advance(frameInterval);
    assert.deepEqual(ring.sample(61), [brightness, brightness, brightness, 255]);
  }
});
