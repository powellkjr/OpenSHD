import {session} from './platform.js';

// The base is a trusted app setting, never a value from a pairing link.
export class AgentClient {
  constructor(base) {
    this.base = new URL(base, document.baseURI);
    this.token = session.get('token');
    this.queue = Promise.resolve();
    this.generation = null;
  }

  async post(path, body, keepalive = false, signal = AbortSignal.timeout(1800)) {
    const headers = {'Content-Type':'application/json'};
    if (path !== 'pair') {
      if (!this.token) throw new Error('403');
      headers.Authorization = 'Bearer ' + this.token;
    }
    const response = await fetch(new URL(path, this.base), {
      method: 'POST', body: JSON.stringify(body), headers, keepalive,
      credentials: 'omit', redirect: 'error', signal
    });
    if (!response.ok) throw new Error(String(response.status));
    return path === 'clip' ? response.arrayBuffer() : response.json();
  }

  // Voice downloads must never block the command queue or radio release.
  clip(id, signal) {
    return this.post('clip', {id}, false, signal);
  }

  async pair(code) {
    this.token = (await this.post('pair', {code})).token;
    session.set('token', this.token);
  }

  // Polling and actions share one queue so a delayed snapshot cannot rewind seq.
  enqueue(request) {
    const result = this.queue.then(request);
    this.queue = result.catch(() => {});
    return result;
  }

  state() {
    return this.enqueue(async () => {
      try {
        const state = await this.post('state', {});
        this.seq = state.seq;
        this.generation = state.generation;
        return state;
      } catch (error) {
        this.generation = null;
        if (error.message === '403') session.set('token', null);
        throw error;
      }
    });
  }

  action(action, fields = {}) {
    const generation = this.generation;
    const expires = performance.now() + 1000;
    const release = action === 'up' || action === 'isac-up';
    return this.enqueue(async () => {
      if (generation === null || generation !== this.generation || (!release && performance.now() > expires)) {
        throw new Error('409');
      }
      try {
        const result = await this.post('action', {action, ...fields, generation, seq:this.seq}, release);
        this.seq++;
        return result.ok;
      } catch (error) {
        // An interrupted action may have been accepted. Wait for an authoritative snapshot.
        this.generation = null;
        throw error;
      }
    });
  }
}
