// One AudioBuffer per utterance keeps fragment boundaries sample-accurate.
// The pack provides the pauses. PCM is little-endian signed 16-bit mono.
function assemble(context, parts) {
  if (parts.some(bytes => !bytes.byteLength || bytes.byteLength % 2)) throw Error('Invalid PCM');
  const count = parts.reduce((n, bytes) => n + bytes.byteLength / 2, 0);
  const buffer = context.createBuffer(1, count, 16000);
  const samples = buffer.getChannelData(0);
  let start = 0;
  for (const bytes of parts) {
    const pcm = new DataView(bytes);
    for (let i = 0; i < pcm.byteLength; i += 2) samples[start++] = pcm.getInt16(i, true) / 32768;
  }
  return buffer;
}

const Audio = globalThis.AudioContext || globalThis.webkitAudioContext;
const isMenu = phrase => /^(menu\.|check\.choice_|radio\.selected)/.test(phrase);
const joined = phrase => phrase === 'party.connected' || phrase === 'party.created';

export class Playback {
  constructor(client, report) {
    this.client = client;
    this.report = report;
    this.supported = !!Audio;
    this.enabled = false;
    this.lastId = 0;
    this.queue = [];
    this.level = 0;
  }

  // This must run directly inside a user's tap on iOS and Android.
  async enable() {
    if (!this.context) {
      this.context = new Audio();
      this.gain = this.context.createGain();
      this.gain.connect(this.context.destination);
    }
    await this.context.resume();
    this.enabled = this.context.state === 'running';
    this.gain.gain.value = this.level / 100;
    this.report(this.enabled ? 'Voice B enabled' : 'Audio blocked. Tap to retry.');
    return this.enabled;
  }

  mute() {
    this.enabled = false;
    this.interrupt();
    this.report('Voice B muted');
  }

  volume(value) {
    if (this.level === value) return;
    this.level = value;
    if (this.gain) this.gain.gain.value = value / 100;
    if (!this.enabled) return;
    if (!value) this.interrupt();
    this.report(value ? 'Voice B enabled' : 'Voice B muted at zero volume');
  }

  interrupt() {
    this.queue.length = 0;
    if (this.active) this.finish(this.active);
  }

  update(state, held) {
    if (state.generation !== this.generation) {
      this.interrupt();
      this.generation = state.generation;
      this.lastId = 0;
    }
    const fresh = state.notices.filter(n => n.kind === 'speech' && n.id > this.lastId);
    if (fresh.length) this.lastId = fresh.at(-1).id;
    if (!state.voiceAvailable || !this.enabled || !this.level || held || state.tx || state.rx ||
        state.isacHeld || document.hidden || this.context.state !== 'running') {
      this.interrupt();
      return;
    }
    for (const notice of fresh) {
      if (notice.phrase === 'radio.selected' && fresh.some(n => joined(n.phrase))) continue;
      if (notice.priority === 'alert' || joined(notice.phrase) || notice.phrase === 'check.complete' ||
          isMenu(this.active?.phrase) || this.active?.phrase === 'party.joining') {
        this.interrupt();
      }
      if (!notice.clips?.length) {
        this.report('Text only for this message');
        continue;
      }
      const expires = performance.now() + (isMenu(notice.phrase) ? 1200 : 4000);
      this.queue.push({...notice, expires});
      if (this.queue.length > 4) this.queue.shift();
      this.next();
    }
  }

  notify(job, on) {
    // LED synchronization is best effort. Session loss must not block audio teardown.
    if (this.client.generation !== this.generation) return;
    this.client.action('playback', {id:job.id, on}).catch(() => {});
  }

  finish(job, status = '') {
    if (this.active !== job) return;
    this.active = null;
    clearTimeout(job.timeout);
    job.controller.abort();
    if (job.source) {
      job.source.onended = null;
      job.source.stop();
      job.source.disconnect();
      this.notify(job, false);
    }
    this.report(status);
    this.next();
  }

  async next() {
    if (this.active) return;
    while (this.queue.length && this.queue[0].expires <= performance.now()) this.queue.shift();
    const job = this.queue.shift();
    if (!job) return;
    this.active = job;
    job.controller = new AbortController();
    job.timeout = setTimeout(() => this.finish(job, 'Audio expired · Text only'), job.expires - performance.now());
    try {
      const clips = new Map();
      for (const id of job.clips) {
        if (!clips.has(id)) clips.set(id, this.client.clip(id, job.controller.signal));
      }
      const parts = await Promise.all(job.clips.map(id => clips.get(id)));
      if (this.active !== job) return;
      clearTimeout(job.timeout);
      if (document.hidden || this.context.state !== 'running' || performance.now() >= job.expires) {
        this.finish(job);
        return;
      }
      const source = this.context.createBufferSource();
      source.buffer = assemble(this.context, parts);
      source.connect(this.gain);
      source.onended = () => this.finish(job);
      source.start();
      job.source = source;
      this.notify(job, true);
      this.report('Voice B speaking');
    } catch {
      this.finish(job, 'Clip unavailable · Text only');
    }
  }
}
