import {AgentClient} from './client.js';
import {session, haptics} from './platform.js';
import {Playback} from './playback.js';

const $ = selector => document.querySelector(selector);
const client = new AgentClient($('meta[name=openshd-api]').content);
const playback = new Playback(client, status => {
  $('#voiceStatus').textContent = status;
  $('#voiceHint').textContent = status || 'Local ISAC playback only.';
  $('#voiceToggle').checked = playback.enabled;
  $('#enableVoice span').textContent = playback.enabled ? 'Mute' : 'Enable voice B';
});
const holds = new Map();
let current, dial, roster;

async function send(name, fields = {}) {
  if (!current) return false;
  if (['menu','voice','ready','not-ready'].includes(name)) fields.check = current.check;
  try {
    if (!await client.action(name, fields)) throw new Error('unavailable');
    if (!['hold','up','isac-up','isac-hold'].includes(name)) $('#error').textContent = '';
    return true;
  } catch (error) {
    const messages = {
      '400':'Check the command and try again.',
      '409':'The agent changed. Wait for the new state and try again.',
      '429':'Too many inputs. Try again in a moment.',
      unavailable:'Action unavailable. Check the command, party and radio.'
    };
    $('#error').textContent = messages[error.message] || 'Connection interrupted. Waiting for the PC.';
    return false;
  }
}

function press(name, source) {
  if (!current || holds.has(name) || document.hidden) return;
  const hold = {source, start: performance.now(), generation: current.generation, check: current.check};
  holds.set(name, hold);
  $('#' + name).classList.add('pressed');
  if (name === 'menu') return;
  const prefix = name === 'ptt' ? '' : 'isac-';
  async function renew(action) {
    const ok = await send(prefix + action);
    if (holds.get(name) !== hold) return;
    if (!ok) return release(name, true);
    hold.timer = setTimeout(() => renew('hold'), 550);
  }
  renew('down');
  // Stop locally in the same event, with radio input ahead of the LED notification.
  playback.interrupt();
}

function release(name, cancel = false) {
  const hold = holds.get(name);
  if (!hold) return;
  holds.delete(name);
  clearTimeout(hold.timer);
  $('#' + name).classList.remove('pressed');
  if (!current || current.generation !== hold.generation) return;
  if (name === 'menu') {
    if (!cancel && current.check === hold.check) send(performance.now() - hold.start >= 600 ? 'back' : 'menu');
  } else {
    send(name === 'ptt' ? 'up' : 'isac-up');
    if (name === 'isac' && !cancel && current.menu === 'Home' && !holds.size) {
      if ($('#command').value.trim()) $('#voice').requestSubmit();
      else $('#command').focus();
    }
  }
}

function releaseAll() {
  dial = null;
  for (const name of holds.keys()) release(name, true);
}

function bindHold(name) {
  const button = $('#' + name);
  button.oncontextmenu = event => event.preventDefault();
  button.onpointerdown = event => {
    if (event.button !== 0 || holds.has(name)) return;
    button.setPointerCapture(event.pointerId);
    press(name, event.pointerId);
  };
  button.onpointerup = button.onpointercancel = button.onlostpointercapture = event => {
    if (holds.get(name)?.source === event.pointerId) release(name, event.type !== 'pointerup');
  };
  button.onkeydown = event => {
    if (event.code !== 'Enter') return;
    event.preventDefault();
    if (!event.repeat) press(name, 'Enter');
  };
  // Assistive technology can invoke a button without sending pointer events.
  button.onclick = event => {
    if (!event.detail && !holds.has(name)) {
      press(name, 'click');
      release(name);
    }
  };
}

const routes = {
  party: ['Party', 'find nearby parties', 'create party channel', 'join party channel'],
  squad: ['Squad', 'list squads', 'create squad', 'join squad'],
  private: ['Private', 'identify nearby agents', 'channel private', 'channel private']
};
const icons = {
  List: 'M4 6h1m4 0h11M4 12h1m4 0h11M4 18h1m4 0h11',
  Create: 'M12 4v16M4 12h16',
  Join: 'M11 4h9v16h-9M3 12h12m-5-5 5 5-5 5',
  Leave: 'M13 4H4v16h9M9 12h12m-5-5 5 5-5 5'
};

function askNumber(prefix) {
  if (!prefix || $('dialog[open]')) return;
  releaseAll();
  $('#entry-title').textContent = prefix === 'channel private' ? 'Select private agent' :
    prefix[0].toUpperCase() + prefix.slice(1);
  $('#code').value = '';
  $('#hint').textContent = '';
  $('#setup').onsubmit = async event => {
    event.preventDefault();
    const code = $('#code').value;
    if (code === '0000') {
      $('#hint').textContent = 'Choose a number from 0001 to 9999.';
      return;
    }
    $('#confirm').disabled = true;
    const ok = await send('voice', {text:prefix + ' ' + code});
    $('#confirm').disabled = false;
    if (ok) $('#entry').close();
    else $('#hint').textContent = 'Unavailable. Check the number and current membership.';
  };
  $('#entry').showModal();
  $('#code').focus();
}

function bindRoutes() {
  $('#cancel').onclick = () => $('#entry').close();
  for (const [key, [label, list, create, join]] of Object.entries(routes)) {
    const panel = document.createElement('section');
    panel.className = 'route ' + key;
    panel.innerHTML = `<div class="bar">
      <button class="expand" aria-expanded="false" aria-controls="${key}-info">
        <svg viewBox="0 0 24 24"><path d="m9 6 6 6-6 6"/></svg><span id="${key}"></span>
      </button></div>`;
    const info = key === 'party' ? $('#party-info') : document.createElement('div');
    info.id = key + '-info';
    info.hidden = true;
    if (key !== 'party') {
      info.innerHTML = '<p></p><button>Switch radio</button>';
      info.querySelector('button').onclick = () => send('voice', {
        text:key === 'private' ? 'channel private ' + current.privateChannel : 'switch to squad channel'
      });
    }
    panel.append(info);
    $('#routes').append(panel);
    const expand = panel.querySelector('.expand');
    expand.onclick = () => {
      info.hidden = !info.hidden;
      expand.setAttribute('aria-expanded', String(!info.hidden));
    };
    const handlers = {
      List: () => send('voice', {text:list}),
      Create: () => askNumber(create),
      Join: () => askNumber(join),
      Leave: () => send('voice', {text:'leave ' + key})
    };
    for (const [name, path] of Object.entries(icons)) {
      const button = document.createElement('button');
      button.title = name + ' ' + key;
      button.setAttribute('aria-label', button.title);
      button.dataset.action = name;
      button.innerHTML = `<svg viewBox="0 0 24 24"><path d="${path}"/></svg>`;
      button.onclick = handlers[name];
      panel.querySelector('.bar').append(button);
    }
  }
}

function renderRoutes(a) {
  for (const [key, [label]] of Object.entries(routes)) {
    const id = a[key + 'Channel'];
    const joined = key === 'party' ? !!a.party : id && id !== 'S0000';
    $('#' + key).textContent = label + ' ' + (id || '—');
    const row = $('.route.' + key);
    for (const button of row.querySelectorAll('[data-action]')) {
      const action = button.dataset.action;
      button.disabled = action !== 'List' && (a.tx || a.checking ||
        (action === 'Leave' ? !joined : key === 'party' && joined));
    }
    if (key === 'party') continue;
    const info = $('#' + key + '-info');
    info.querySelector('p').textContent = joined ?
      (key === 'private' ? 'Agent ' + id.slice(1) : 'Squad ' + id.slice(1)) :
      (key === 'private' ? 'No private agent selected' : 'No squad joined');
    info.querySelector('button').hidden = !joined || a.activeChannelId === id || a.checking;
  }
}

function bindControls() {
  bindRoutes();
  ['isac','ptt','menu'].forEach(bindHold);
  for (const name of ['left','right','check','switch','ready']) {
    $('#' + name).onclick = () => send(name);
  }
  $('#no').onclick = () => send('not-ready');
  $('#timerButton').onclick = () => send('timer');

  $('#voice').onsubmit = async event => {
    event.preventDefault();
    const field = $('#command');
    const text = field.value.trim();
    if (text && await send('voice', {text}) && field.value.trim() === text) field.value = '';
  };
  const keys = {Space:'ptt', ArrowUp:'isac', ArrowDown:'menu', ArrowLeft:'left', ArrowRight:'right', Escape:'back'};
  window.addEventListener('keydown', event => {
    if (event.target instanceof HTMLInputElement || $('dialog[open]') || event.altKey || event.ctrlKey || event.metaKey) return;
    const name = keys[event.code];
    if (!name) return;
    event.preventDefault();
    if (event.repeat) return;
    if (['left','right','back'].includes(name)) send(name);
    else press(name, event.code);
  });
  window.addEventListener('keyup', event => {
    for (const [name, hold] of holds) if (hold.source === event.code) release(name);
  });
  for (const event of ['blur','pagehide','offline']) window.addEventListener(event, releaseAll);
  for (const event of ['pagehide','offline']) window.addEventListener(event, () => playback.interrupt());
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) {
      releaseAll();
      playback.interrupt();
    }
  });

  const ring = $('#ring');
  function angle(event) {
    const box = ring.getBoundingClientRect();
    return Math.atan2(event.clientY - box.top - box.height / 2, event.clientX - box.left - box.width / 2);
  }
  ring.onpointerdown = event => {
    if (dial || event.button !== 0) return;
    ring.setPointerCapture(event.pointerId);
    dial = {id:event.pointerId, angle:angle(event), last:0};
  };
  ring.onpointermove = event => {
    if (dial?.id !== event.pointerId || performance.now() - dial.last < 85) return;
    const delta = angle(event) - dial.angle;
    const turn = Math.atan2(Math.sin(delta), Math.cos(delta));
    if (Math.abs(turn) < Math.PI / 6) return;
    send(turn > 0 ? 'right' : 'left');
    dial.angle = angle(event);
    dial.last = performance.now();
  };
  ring.onlostpointercapture = () => { dial = null; };
}

async function toggleVoice() {
  if (playback.enabled) return playback.mute();
  $('#enableVoice').disabled = $('#voiceToggle').disabled = true;
  try {
    if (await playback.enable()) {
      if (!playback.level) playback.report('Raise volume to hear voice B');
      else if (current && !current.tx && !current.rx && !current.isacHeld) await send('voice', {text:'status'});
    }
  } catch {
    playback.report('Audio blocked. Tap to retry.');
  } finally {
    $('#enableVoice').disabled = $('#voiceToggle').disabled = false;
  }
}

function bindSettings() {
  $('#enableVoice').onclick = $('#voiceToggle').onchange = toggleVoice;
  $('#settings').onclick = () => {
    releaseAll();
    $('#preferences').showModal();
  };
  $('#close').onclick = () => $('#preferences').close();
  $('#vibrate').disabled = !haptics.supported;
  $('#vibrate').checked = haptics.supported && session.get('vibration') === 'on';
  $('#support').textContent = haptics.supported ? 'Vibration depends on your browser and phone settings.' : 'Visual haptic feedback only on this browser.';
  $('#vibrate').onchange = event => {
    session.set('vibration', event.target.checked ? 'on' : 'off');
    haptics.pulse();
  };
  for (const name of ['volume','brightness']) {
    const input = $('#' + name);
    input.oninput = () => {
      input.dataset.editing = 'true';
      if (name === 'volume') playback.volume(input.valueAsNumber);
      $('output[for=' + name + ']').value = input.value + '%';
    };
    input.onchange = async () => {
      await send(name, {value:input.valueAsNumber});
      delete input.dataset.editing;
    };
    input.onblur = () => delete input.dataset.editing;
  }
}

function renderRing(a) {
  const stops = [...a.pixels, a.pixels[0]].map((rgb,i) => 'rgb(' + rgb + ') ' + i*360/a.pixels.length + 'deg');
  $('#ring').style.setProperty('--colors', 'conic-gradient(' + stops.join(',') + ')');
  const selecting = !a.demoSelected && ['menu-preview','channel-preview'].includes(a.effect);
  const menuOpen = a.menuRemaining > 0;
  const overlay = a.checking || menuOpen || a.demoSelected;
  $('h1').hidden = overlay;
  $('#overlay').hidden = !overlay;
  $('#ring').classList.toggle('selecting', selecting);
  $('#mode').textContent = a.checking ? 'Check' : menuOpen ? 'Menu' : a.demoSelected ? 'Demo' : 'Channel';
  $('strong').textContent = a.checking ? (a.readyChoice || 'Pending') :
    menuOpen ? a.menu : selecting ? a.channel : a.effect.replaceAll('-', ' ');
  $('#ptt').className = a.channel + (holds.has('ptt') ? ' pressed' : '');
  $('#route').textContent = routes[a.channel][0] + ' ' + (a.activeChannelId || '—');
  $('#menu').classList.toggle('active', menuOpen || !!a.readyChoice || !!a.menuHeld);
  $('#menu').style.setProperty('--remaining', (a.menuRemaining / 30) + '%');
  $('#menu').textContent = a.demoSelected ? (a.demoPlaying ? 'Pause' : 'Play') : menuOpen || a.readyChoice ? 'Select' : 'Menu';
}

function renderParty(a) {
  renderRoutes(a);
  $('#switchRow').hidden = !a.party || a.checking || a.activeChannelId === a.partyChannel;
  $('#leader').hidden = a.role !== 'Leader';
  $('#check').hidden = a.checking;
  $('#response').hidden = !a.readyChoice;
  const key = JSON.stringify([a.members, a.checking]);
  if (key === roster) return;
  roster = key;
  $('ul').replaceChildren(...a.members.map(member => {
    const row = document.createElement('li'), status = document.createElement('span');
    if (a.checking) {
      status.textContent = ['Pending','Ready','Not ready','Outside check'][member.ready];
      status.dataset.ready = member.ready;
    }
    row.append('Agent ' + member.id, status);
    return row;
  }));
}

function render(a) {
  $('main').hidden = false;
  $('#settings').disabled = false;
  $('#link').textContent = a.playing ? 'PC linked' : 'Paused';
  $('#link').classList.toggle('live', a.playing);
  $('#number').textContent = a.id;
  $('#role').textContent = a.role + (a.party ? ' · Party ' + a.partyChannel : '');
  const sec = Math.ceil(a.timer / 1000);
  $('#timer').textContent = Math.floor(sec/60) + ':' + String(sec%60).padStart(2,'0');
  $('#radio span').textContent = a.online ? 'Radio online' : 'Radio offline';
  $('#radio').classList.toggle('active', a.online);
  $('#motor').title = a.haptic ? 'Haptic pulse' : 'Haptic idle';
  $('#motor').classList.toggle('active', !!a.haptic);
  $('#channels').textContent = 'Party ' + a.partyChannel + ' · Squad ' + a.squadChannel + ' · Private ' + (a.privateChannel || '—');
  for (const name of ['volume','brightness']) {
    const input = $('#' + name);
    if (!input.dataset.editing) {
      input.value = a[name];
      $('output[for=' + name + ']').value = a[name] + '%';
    }
  }
  renderRing(a);
  renderParty(a);
  const available = playback.supported && a.voiceAvailable;
  $('#enableVoice').hidden = !available;
  $('#voiceToggle').disabled = !available || $('#enableVoice').disabled;
  if (!available) {
    $('#voiceHint').textContent = playback.supported ? 'Voice B unavailable. Text only.' : 'Audio unsupported. Text only.';
  }
  if (!$('#volume').dataset.editing) playback.volume(a.volume);
  playback.update(a, holds.has('ptt') || holds.has('isac'));
  $('#speech').textContent = a.speech[0] || 'Awaiting command.';
  if (a.notices.some(notice => notice.kind === 'haptic')) haptics.pulse();
  const messages = a.notices.filter(notice => notice.kind === 'speech');
  if (messages.length) $('#announcements').textContent = messages.map(notice => notice.text).join(' ');
}

async function refresh() {
  let delay = 120;
  try {
    const state = await client.state();
    const previous = current;
    current = state;
    if (previous && previous.generation !== current.generation) releaseAll();
    render(state);
    if (state.inputPrompt && state.inputPrompt !== previous?.inputPrompt) askNumber(state.inputPrompt);
  } catch (error) {
    releaseAll();
    playback.interrupt();
    current = null;
    $('main').hidden = true;
    $('dialog[open]')?.close();
    $('#settings').disabled = true;
    $('#link').classList.remove('live');
    if (error.message === '403') {
      $('#link').textContent = 'Unpaired';
      $('#error').textContent = 'Choose Add agent on the PC for a new link or QR code.';
      return;
    }
    $('#link').textContent = 'Reconnecting…';
    delay = 1000;
  }
  setTimeout(refresh, document.hidden ? 1200 : delay);
}

class AgentView extends HTMLElement {
  async connectedCallback() {
    const code = location.hash.slice(1);
    if (code) {
      try {
        await client.pair(code);
        history.replaceState(null, '', location.pathname);
      } catch (error) {
        $('#link').textContent = 'Pairing failed';
        $('#error').textContent = error.message === '403' ? 'Scan a fresh QR code from the PC.' : 'Check Wi-Fi and reload.';
        return;
      }
    }
    bindControls();
    bindSettings();
    refresh();
  }
}
customElements.define('shd-agent', AgentView);
