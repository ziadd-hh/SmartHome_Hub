/* =====================================================================
   SmartHome Hub - frontend
   The browser only DISPLAYS the home and SENDS what the user does.
   Every rule and all six design patterns run in the C++ program;
   this file talks to it through /api/... requests.
   ===================================================================== */
'use strict';

/* ---------------------------------------------------------------- icons */
const ICONS = {
  home: '<path d="M3 11l9-8 9 8"/><path d="M5 10v10h14V10"/><path d="M10 20v-6h4v6"/>',
  grid: '<rect x="3" y="3" width="7" height="7" rx="2"/><rect x="14" y="3" width="7" height="7" rx="2"/><rect x="3" y="14" width="7" height="7" rx="2"/><rect x="14" y="14" width="7" height="7" rx="2"/>',
  power: '<path d="M12 3v9"/><path d="M6.3 7a8 8 0 1 0 11.4 0"/>',
  moon: '<path d="M21 12.8A9 9 0 1 1 11.2 3a7 7 0 0 0 9.8 9.8z"/>',
  sun: '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/>',
  light: '<path d="M9 18h6M10 21h4"/><path d="M12 3a6 6 0 0 0-3.6 10.8c.7.5 1.1 1.3 1.1 2.2h5c0-.9.4-1.7 1.1-2.2A6 6 0 0 0 12 3z"/>',
  ac: '<path d="M12 2v20M3.3 7l17.4 10M20.7 7L3.3 17"/><path d="M9 3.5l3 2 3-2M9 20.5l3-2 3 2"/>',
  fan: '<circle cx="12" cy="12" r="1.6"/><path d="M12 10.4C11 7 11.6 3.5 14.6 3.5c2.3 0 2.6 3.6-2.6 6.9z"/><path d="M12 10.4C11 7 11.6 3.5 14.6 3.5c2.3 0 2.6 3.6-2.6 6.9z" transform="rotate(120 12 12)"/><path d="M12 10.4C11 7 11.6 3.5 14.6 3.5c2.3 0 2.6 3.6-2.6 6.9z" transform="rotate(240 12 12)"/>',
  lock: '<rect x="5" y="11" width="14" height="10" rx="2.5"/><path d="M8 11V7a4 4 0 0 1 8 0v4"/><path d="M12 15v2"/>',
  unlock: '<rect x="5" y="11" width="14" height="10" rx="2.5"/><path d="M8 11V7a4 4 0 0 1 7.6-1.7"/><path d="M12 15v2"/>',
  plug: '<path d="M9 2v5M15 2v5"/><path d="M6 7h12v4a6 6 0 0 1-12 0z"/><path d="M12 17v5"/>',
  plus: '<path d="M12 5v14M5 12h14"/>',
  minus: '<path d="M5 12h14"/>',
  undo: '<path d="M9 14L4 9l5-5"/><path d="M4 9h11a5 5 0 0 1 0 10h-3"/>',
  redo: '<path d="M15 14l5-5-5-5"/><path d="M20 9H9a5 5 0 0 0 0 10h3"/>',
  leaf: '<path d="M5 21c0-9.5 6-15 15-16-1 9-6.5 15-15 16z"/><path d="M5 21l8.5-8.5"/>',
  sofa: '<path d="M4 11V8a3 3 0 0 1 3-3h10a3 3 0 0 1 3 3v3"/><path d="M2 13a2 2 0 0 1 4 0v2h12v-2a2 2 0 0 1 4 0v5H2z"/><path d="M5 18v2M19 18v2"/>',
  away: '<path d="M14 3h5a2 2 0 0 1 2 2v14a2 2 0 0 1-2 2h-5"/><path d="M10 17l-5-5 5-5"/><path d="M5 12h11"/>',
  bolt: '<path d="M13 2L4 14h7l-1 8 9-12h-7z"/>',
  clock: '<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/>',
  mic: '<rect x="9" y="3" width="6" height="11" rx="3"/><path d="M5 11a7 7 0 0 0 14 0M12 18v3"/>',
  sunDim: '<circle cx="12" cy="12" r="4"/><path d="M12 8a4 4 0 0 1 0 8z" fill="currentColor"/><path d="M12 3v1M12 20v1M3 12h1M20 12h1M5.6 5.6l.7.7M17.7 17.7l.7.7M5.6 18.4l.7-.7M17.7 6.3l.7-.7"/>',
  trash: '<path d="M4 7h16"/><path d="M10 11v6M14 11v6"/><path d="M6 7l1 13h10l1-13"/><path d="M9 7V4h6v3"/>',
  edit: '<path d="M4 20h4L19 9l-4-4L4 16z"/><path d="M13.5 6.5l4 4"/>',
  check: '<path d="M5 12l5 5 9-10"/>',
  x: '<path d="M6 6l12 12M18 6L6 18"/>',
  bell: '<path d="M6 16v-5a6 6 0 0 1 12 0v5l2 2H4z"/><path d="M10 21h4"/>',
  alert: '<circle cx="12" cy="12" r="9"/><path d="M12 7v6M12 16.5v.5"/>',
  activity: '<path d="M3 12h4l3-8 4 16 3-8h4"/>',
  sparkles: '<path d="M12 3l1.8 4.7 4.7 1.8-4.7 1.8L12 16l-1.8-4.7L5.5 9.5l4.7-1.8z"/><path d="M19 15l.8 2 2 .8-2 .8-.8 2-.8-2-2-.8 2-.8z"/>',
  monitor: '<rect x="3" y="4" width="18" height="12" rx="2"/><path d="M8 20h8M12 16v4"/>',
  settings: '<circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.7 1.7 0 0 0 .3 1.8l.1.1a2 2 0 1 1-2.8 2.8l-.1-.1a1.7 1.7 0 0 0-1.8-.3 1.7 1.7 0 0 0-1 1.5V21a2 2 0 1 1-4 0v-.1a1.7 1.7 0 0 0-1.1-1.5 1.7 1.7 0 0 0-1.8.3l-.1.1a2 2 0 1 1-2.8-2.8l.1-.1a1.7 1.7 0 0 0 .3-1.8 1.7 1.7 0 0 0-1.5-1H3a2 2 0 1 1 0-4h.1a1.7 1.7 0 0 0 1.5-1.1 1.7 1.7 0 0 0-.3-1.8l-.1-.1a2 2 0 1 1 2.8-2.8l.1.1a1.7 1.7 0 0 0 1.8.3H9a1.7 1.7 0 0 0 1-1.5V3a2 2 0 1 1 4 0v.1a1.7 1.7 0 0 0 1 1.5 1.7 1.7 0 0 0 1.8-.3l.1-.1a2 2 0 1 1 2.8 2.8l-.1.1a1.7 1.7 0 0 0-.3 1.8V9a1.7 1.7 0 0 0 1.5 1H21a2 2 0 1 1 0 4h-.1a1.7 1.7 0 0 0-1.5 1z"/>',
  link: '<path d="M10 14a4 4 0 0 0 5.7 0l3-3a4 4 0 0 0-5.7-5.7l-1 1"/><path d="M14 10a4 4 0 0 0-5.7 0l-3 3a4 4 0 0 0 5.7 5.7l1-1"/>',
};

function icon(name, cls = '') {
  const body = ICONS[name] || ICONS.plug;
  return `<svg class="ic i-${name} ${cls}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${body}</svg>`;
}

/* ---------------------------------------------------------------- helpers */
const $ = (s, root = document) => root.querySelector(s);
const $$ = (s, root = document) => [...root.querySelectorAll(s)];
const esc = (v) => String(v ?? '').replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));

function ago(ms) {
  const s = Math.round((Date.now() - ms) / 1000);
  if (s < 5) return 'just now';
  if (s < 60) return s + ' s ago';
  const m = Math.round(s / 60);
  if (m < 60) return m + ' min ago';
  const h = Math.round(m / 60);
  if (h < 24) return h + ' h ago';
  return new Date(ms).toLocaleDateString();
}

function shake(el) {
  if (!el) return;
  el.classList.remove('shake');
  void el.offsetWidth;
  el.classList.add('shake');
  el.addEventListener('animationend', () => el.classList.remove('shake'), { once: true });
}

/** Animated number (counts from the old value to the new one). */
function countTo(el, to) {
  const from = parseFloat(el.dataset.v || 0);
  if (from === to) { el.textContent = to; return; }
  el.dataset.v = to;
  const start = performance.now();
  const step = (t) => {
    const p = Math.min(1, (t - start) / 700);
    el.textContent = Math.round(from + (to - from) * (1 - Math.pow(1 - p, 3)));
    if (p < 1) requestAnimationFrame(step);
  };
  requestAnimationFrame(step);
}

/**
 * Keeps a list of elements in sync with data WITHOUT rebuilding everything:
 * new items get an entrance animation, changed items are updated in place,
 * removed items disappear. This keeps animations smooth while the page
 * refreshes every second.
 */
function syncList(box, items, { key, html, cls = () => '', after, empty = '' }) {
  if (!items.length) {
    if (box.dataset.state !== 'empty') { box.innerHTML = empty; box.dataset.state = 'empty'; }
    return;
  }
  if (box.dataset.state !== 'list') { box.innerHTML = ''; box.dataset.state = 'list'; }
  const old = new Map();
  for (const el of [...box.children]) {
    if (el.dataset.sk !== undefined) old.set(el.dataset.sk, el); else el.remove();
  }
  const firstFill = old.size === 0;
  items.forEach((item, i) => {
    const k = String(key(item));
    const h = html(item);
    const c = cls(item);
    let el = old.get(k);
    if (el) old.delete(k);
    else {
      el = document.createElement('div');
      el.dataset.sk = k;
      el.classList.add('enter');
      if (firstFill) el.style.animationDelay = Math.min(i, 10) * 45 + 'ms';
      el.addEventListener('animationend', (e) => {
        if (e.target === el) { el.classList.remove('enter'); el.style.animationDelay = ''; }
      });
    }
    if (el._cls !== c) {
      const entering = el.classList.contains('enter');
      el.className = c + (entering ? ' enter' : '');
      el._cls = c;
    }
    if (el._h !== h) { el.innerHTML = h; el._h = h; }
    if (after) after(el, item);
    if (box.children[i] !== el) box.insertBefore(el, box.children[i] || null);
  });
  old.forEach((el) => el.remove());
}

const Reveal = {
  io: new IntersectionObserver((entries) => entries.forEach((en) => {
    if (en.isIntersecting) { en.target.classList.add('in'); Reveal.io.unobserve(en.target); }
  }), { threshold: 0.08 }),
  watch() { $$('.reveal:not(.in)').forEach((el) => this.io.observe(el)); },
};

const Toast = {
  show(message, type = 'info') {
    const box = $('#toasts');
    const t = document.createElement('div');
    t.className = 'toast ' + type;
    const ic = type === 'error' ? 'alert' : type === 'warn' ? 'bell' : type === 'success' ? 'check' : 'bell';
    t.innerHTML = icon(ic) + `<span>${esc(message)}</span>`;
    box.appendChild(t);
    while (box.children.length > 3) box.firstChild.remove();
    requestAnimationFrame(() => requestAnimationFrame(() => t.classList.add('show')));
    const duration = Number(App.state?.config?.toastDuration) || 3500;
    setTimeout(() => { t.classList.add('hide'); setTimeout(() => t.remove(), 450); }, duration);
  },
};

const Modal = {
  init() {
    this.el = $('#overlay');
    $('#modalCancel').onclick = () => this.close(false);
    this.el.addEventListener('mousedown', (e) => { if (e.target === this.el) this.close(false); });
    document.addEventListener('keydown', (e) => { if (e.key === 'Escape' && this.el.classList.contains('open')) this.close(false); });
    $('#modalForm').addEventListener('submit', async (e) => {
      e.preventDefault();
      if (this.onOk && (await this.onOk($('#modalBody'))) === false) { shake($('.modal')); return; }
      this.close(true);
    });
  },
  open({ title, body = '', ok = 'OK', onOk = null }) {
    $('#modalTitle').textContent = title;
    $('#modalBody').innerHTML = body;
    $('#modalOk').textContent = ok;
    this.onOk = onOk;
    this.el.classList.add('open');
    setTimeout(() => ($('#modalBody input') || $('#modalOk')).focus(), 80);
    return new Promise((resolve) => { this.resolve = resolve; });
  },
  close(value) {
    this.el.classList.remove('open');
    if (this.resolve) { this.resolve(value); this.resolve = null; }
  },
  confirm(title, text, ok = 'Confirm') {
    return this.open({ title, body: `<p class="muted">${esc(text)}</p>`, ok });
  },
};

/* ---------------------------------------------------------------- server */
const Api = {
  async state() {
    const r = await fetch('/api/state', { cache: 'no-store' });
    if (!r.ok) throw new Error('offline');
    return r.json();
  },
  async post(path, params = {}) {
    let r;
    try {
      r = await fetch('/api' + path, {
        method: 'POST',
        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body: new URLSearchParams(params),
      });
    } catch (e) {
      throw new Error("Can't reach SmartHome Hub. Is SmartHomeHub.exe running?");
    }
    const data = await r.json().catch(() => ({ ok: false, error: 'Unexpected reply from the server' }));
    if (!data.ok) throw new Error(data.error || 'Something went wrong');
    return data;
  },
};

/* ---------------------------------------------------------------- small views */
const FEED_ICON = { added: 'plus', removed: 'trash', updated: 'sparkles', config: 'settings' };
function feedIcon(item) {
  if (FEED_ICON[item.kind]) return FEED_ICON[item.kind];
  if (item.property === 'power') return 'power';
  if (item.property === 'info') return 'edit';
  return 'activity';
}
function feedItem(item) {
  return `<span class="fi">${icon(feedIcon(item))}</span><div class="ft"><p>${esc(item.message)}</p><time>${ago(item.time)}</time></div>`;
}
function summary(d) {
  const parts = d.controls.map((c) => `${c.label} ${c.value}${c.unit}`);
  return [d.status, ...parts].join(' · ');
}
const emptyNote = (text) => `<p class="empty">${esc(text)}</p>`;

/* ---------------------------------------------------------------- device tiles */
const Tiles = {
  spin(d) {
    const s = d.controls.find((c) => c.key === 'speed');
    return s ? (1.45 - Number(s.value) * 0.23).toFixed(2) : '1';
  },
  control(c) {
    if (c.kind === 'range') {
      return `<div class="ctl"><div class="ctl-row"><span>${esc(c.label)}</span><output>${esc(c.value)}${esc(c.unit)}</output></div>
        <input type="range" data-act="setting" data-setting="${esc(c.key)}" data-unit="${esc(c.unit)}" min="${c.min}" max="${c.max}" step="${c.step}" value="${esc(c.value)}" aria-label="${esc(c.label)}"></div>`;
    }
    return `<div class="ctl"><div class="ctl-row"><span>${esc(c.label)}</span></div>
      <select data-act="setting" data-setting="${esc(c.key)}" aria-label="${esc(c.label)}">${c.options.map((o) => `<option ${o === c.value ? 'selected' : ''}>${esc(o)}</option>`).join('')}</select></div>`;
  },
  html(d, manage) {
    return `<div class="tile-top">
        <div class="tile-icon" style="--spin:${Tiles.spin(d)}s">${icon(d.icon)}</div>
        <span class="toggle" title="${d.locking ? 'Lock / unlock' : 'On / off'}"><input type="checkbox" data-act="power" ${d.isOn ? 'checked' : ''} aria-label="Power"><span></span></span>
      </div>
      <div class="tile-name" title="${esc(d.name)}">${esc(d.name)}</div>
      <div class="tile-sub">${esc(d.room)} · <b>${esc(d.status)}</b></div>
      ${d.controls.map(Tiles.control).join('')}
      <div class="tile-extras" data-extras></div>
      ${manage ? `<div class="tile-actions">
        <button class="icon-btn sm" data-act="edit" title="Edit">${icon('edit')}</button>
        <button class="icon-btn sm" data-act="remove" title="Remove">${icon('trash')}</button></div>` : ''}`;
  },
  extras(el, d) {
    const box = el.querySelector('[data-extras]');
    const h = d.extras.map((e) => `<span class="xchip">${icon(e.icon)}${esc(e.text)}</span>`).join('');
    if (box && box._h !== h) { box.innerHTML = h; box._h = h; }
  },
  sync(box, devices, manage, empty) {
    syncList(box, devices, {
      key: (d) => d.id,
      cls: (d) => 'tile' + (d.isOn ? ' on' : ''),
      html: (d) => Tiles.html(d, manage),
      after: Tiles.extras,
      empty: emptyNote(empty),
    });
  },
  /** One set of event handlers for a whole container of tiles. */
  bind(box) {
    box.addEventListener('input', (e) => {
      const t = e.target;
      if (t.type === 'range') { const out = t.closest('.ctl').querySelector('output'); if (out) out.textContent = t.value + (t.dataset.unit || ''); }
    });
    box.addEventListener('change', (e) => {
      const t = e.target;
      const tile = t.closest('[data-sk]');
      if (!tile) return;
      const id = tile.dataset.sk;
      if (t.dataset.act === 'power') App.act('/command', { id, action: 'power', on: t.checked ? 1 : 0 });
      if (t.dataset.act === 'setting') App.act('/command', { id, action: 'setting', key: t.dataset.setting, value: t.value });
    });
    box.addEventListener('click', (e) => {
      const b = e.target.closest('button[data-act]');
      const tile = b && b.closest('[data-sk]');
      if (!tile) return;
      if (b.dataset.act === 'edit') Devices.edit(tile.dataset.sk);
      if (b.dataset.act === 'remove') Devices.remove(tile.dataset.sk);
    });
  },
};

/* ====================================================================== PAGES */

/* ---------- Home (tiles come from the snapshot kept up to date by the Observer) ---------- */
const Home = {
  room: 'All',
  mount() {
    $$('.stat-ic').forEach((el) => { el.innerHTML = icon(el.dataset.icon); });
    Tiles.bind($('#homeTiles'));
    $('#homeModes').addEventListener('click', (e) => {
      const b = e.target.closest('[data-mode]');
      if (b) App.act('/mode', { key: b.dataset.mode });
    });
    $('#roomChips').addEventListener('click', (e) => {
      const b = e.target.closest('[data-room]');
      if (!b) return;
      this.room = b.dataset.room;
      this.render(App.state);
    });
  },
  render(s) {
    const h = s.home;
    const hour = new Date().getHours();
    $('#greeting').textContent = hour < 12 ? 'Good morning' : hour < 18 ? 'Good afternoon' : 'Good evening';
    const mode = s.modes.find((m) => m.key === s.mode);
    $('#heroSub').textContent = `${h.stats.total} devices · ${h.stats.on} running · ${mode ? mode.name + ' mode' : 'no mode'}`;
    countTo($('#statTotal'), h.stats.total);
    countTo($('#statOn'), h.stats.on);
    countTo($('#statOff'), h.stats.off);
    countTo($('#statRooms'), h.stats.rooms);

    const seg = $('#homeModes');
    if (seg.children.length !== s.modes.length) {
      seg.innerHTML = s.modes.map((m) => `<button data-mode="${m.key}">${icon(m.icon)}${esc(m.name)}</button>`).join('');
    }
    $$('button', seg).forEach((b) => b.classList.toggle('active', b.dataset.mode === s.mode));

    const rooms = ['All', ...new Set(h.devices.map((d) => d.room))];
    if (!rooms.includes(this.room)) this.room = 'All';
    syncList($('#roomChips'), rooms, {
      key: (r) => r,
      cls: (r) => 'chip-wrap',
      html: (r) => `<button class="chip ${r === this.room ? 'active' : ''}" data-room="${esc(r)}">${esc(r)}</button>`,
    });
    const shown = this.room === 'All' ? h.devices : h.devices.filter((d) => d.room === this.room);
    Tiles.sync($('#homeTiles'), shown, false, 'No devices yet. Add one from the Devices page.');

    syncList($('#homeActivity'), s.activity.slice(0, 6), { key: (a) => a.id + '-' + a.time, html: feedItem, empty: emptyNote('No activity yet.') });
    syncList($('#homeNotes'), s.notifications.slice(0, 6), {
      key: (n) => n.id,
      html: (n) => `<span class="fi">${icon(n.type === 'warn' ? 'alert' : 'bell')}</span><div class="ft"><p>${esc(n.message)}</p><time>${ago(n.time)}</time></div>`,
      empty: emptyNote('No notifications yet.'),
    });
  },
};

/* ---------- Devices: add (Factory Method) and manage ---------- */
const Devices = {
  type: null,
  mount() {
    $('#typeGrid').addEventListener('click', (e) => {
      const card = e.target.closest('[data-type]');
      if (card) this.pick(card.dataset.type);
    });
    $('#addForm').addEventListener('submit', (e) => { e.preventDefault(); this.add(); });
    $('#addSettings').addEventListener('input', (e) => {
      const out = e.target.closest('label')?.querySelector('b');
      if (out && e.target.type === 'range') out.textContent = e.target.value + (e.target.dataset.unit || '');
    });
    $('#addSubmit').innerHTML = icon('plus') + 'Add device';
    Tiles.bind($('#manageList'));
  },
  pick(type) {
    this.type = type;
    const t = App.state.types.find((x) => x.type === type);
    $$('#typeGrid [data-type]').forEach((c) => c.setAttribute('aria-pressed', String(c.dataset.type === type)));
    $('#addForm').classList.remove('locked');
    $('#addSettings').innerHTML = t.schema.map((s) => s.kind === 'range'
      ? `<label>${esc(s.label)} <b>${esc(s.default)}${esc(s.unit)}</b><input type="range" data-setting="${esc(s.key)}" data-unit="${esc(s.unit)}" min="${s.min}" max="${s.max}" value="${esc(s.default)}"></label>`
      : `<label>${esc(s.label)}<select data-setting="${esc(s.key)}">${s.options.map((o) => `<option ${o === s.default ? 'selected' : ''}>${esc(o)}</option>`).join('')}</select></label>`).join('');
    $('#addOn').closest('label').firstChild.textContent = t.type === 'lock' ? 'Start locked ' : 'Start switched on ';
    setTimeout(() => $('#addName').focus(), 50);
  },
  async add() {
    if (!this.type) { shake($('#typeGrid')); Toast.show('Choose a device type first', 'warn'); return; }
    const params = { type: this.type, name: $('#addName').value, room: $('#addRoom').value, on: $('#addOn').checked ? 1 : 0 };
    $$('#addSettings [data-setting]').forEach((el) => { params['s_' + el.dataset.setting] = el.value; });
    const r = await App.act('/devices/add', params, { shakeOnError: $('#addSubmit') });
    if (!r) return;
    $('#addName').value = '';
    const id = r.data;
    setTimeout(() => {
      const tile = $(`#manageList [data-sk="${CSS.escape(id)}"]`);
      if (tile) { tile.scrollIntoView({ behavior: 'smooth', block: 'center' }); tile.classList.add('flash'); setTimeout(() => tile.classList.remove('flash'), 3000); }
    }, 80);
  },
  async edit(id) {
    const d = App.state.devices.find((x) => x.id === id);
    if (!d) return;
    await Modal.open({
      title: 'Edit device',
      ok: 'Save',
      body: `<label>Name<input id="editName" maxlength="30" value="${esc(d.name)}"></label>
             <label>Room<input id="editRoom" maxlength="30" list="roomList" value="${esc(d.room)}"></label>`,
      onOk: async () => {
        const name = $('#editName').value.trim(), room = $('#editRoom').value.trim();
        if (!name || !room) return false;
        return (await App.act('/devices/update', { id, name, room }, { toast: true })) ? true : false;
      },
    });
  },
  async remove(id) {
    const d = App.state.devices.find((x) => x.id === id);
    if (!d) return;
    if (await Modal.confirm('Remove device?', `"${d.name}" will be removed from your home.`, 'Remove')) App.act('/devices/remove', { id });
  },
  render(s) {
    syncList($('#typeGrid'), s.types, {
      key: (t) => t.type,
      cls: () => 'tcard-slot',
      html: (t) => `<button type="button" class="tcard" data-type="${t.type}" aria-pressed="${t.type === this.type}">
          <span class="tc-ic">${icon(t.icon)}</span><div><h4>${esc(t.label)}</h4><p>${esc(t.description)}</p></div></button>`,
    });
    $('#roomList').innerHTML = [...new Set(['Living Room', 'Bedroom', 'Kitchen', 'Bathroom', 'Office', 'Entrance', 'Garage', ...s.rooms])]
      .map((r) => `<option value="${esc(r)}">`).join('');
    $('#deviceCount').textContent = `${s.devices.length} device${s.devices.length === 1 ? '' : 's'} · ${s.rooms.length} room${s.rooms.length === 1 ? '' : 's'}`;

    syncList($('#manageList'), s.rooms, {
      key: (room) => room,
      cls: () => 'room-group',
      html: (room) => `<h3 class="room-title">${esc(room)}<span data-count></span></h3><div class="tiles" data-room-tiles></div>`,
      after: (el, room) => {
        const list = s.devices.filter((d) => d.room === room);
        el.querySelector('[data-count]').textContent = list.length;
        Tiles.sync(el.querySelector('[data-room-tiles]'), list, true, '');
      },
      empty: emptyNote('No devices yet. Choose a type above to add your first one.'),
    });
  },
};

/* ---------- Modes (Strategy) ---------- */
const Modes = {
  mount() {
    $('#modeCards').addEventListener('click', (e) => {
      const b = e.target.closest('[data-mode]');
      if (b) App.act('/mode', { key: b.dataset.mode });
    });
  },
  render(s) {
    const box = $('#modeCards');
    if (box.children.length !== s.modes.length) {
      box.innerHTML = s.modes.map((m) => `<button class="mcard" data-mode="${m.key}">
          <span class="m-ic">${icon(m.icon)}</span><h3>${esc(m.name)}</h3><p>${esc(m.description)}</p>
          <span class="state">${icon('check')} Active</span></button>`).join('');
    }
    $$('.mcard', box).forEach((c) => c.classList.toggle('active', c.dataset.mode === s.mode));
    $('#modeHint').textContent = `Eco keeps the AC at ${s.config.ecoTemperature}°C and Comfort at ${s.config.comfortTemperature}°C. You can change both in Settings.`;
    syncList($('#modeActions'), s.lastActions, {
      key: (a) => s.modeRuns + '-' + a,
      html: (a) => `<span class="fi">${icon('check')}</span><div class="ft"><p>${esc(a)}</p></div>`,
      empty: emptyNote(s.modeRuns ? 'Everything already matched this mode.' : 'Pick a mode to see what changes.'),
    });
    syncList($('#modeDevices'), s.devices, {
      key: (d) => d.id,
      cls: (d) => (d.isOn ? 'on' : ''),
      html: (d) => `<span class="fi">${icon(d.icon)}</span><div class="ft"><p>${esc(d.name)}</p><small>${esc(summary(d))}</small></div>`,
      empty: emptyNote('No devices.'),
    });
  },
};

/* ---------- Remote (Command) ---------- */
const Remote = {
  id: null,
  mount() {
    $('#rUndo').innerHTML = icon('undo') + '<span>Undo</span>';
    $('#rRedo').innerHTML = icon('redo') + '<span>Redo</span>';
    $('#rNight').innerHTML = icon('moon') + '<span>Good night</span>';
    $('#remoteSel').addEventListener('change', (e) => { this.id = e.target.value; this.render(App.state); });
    $('#remotePower').addEventListener('click', (e) => {
      const b = e.target.closest('[data-power]');
      if (b && this.id) App.act('/command', { id: this.id, action: 'power', on: b.dataset.power });
    });
    $('#remoteSteps').addEventListener('click', (e) => {
      const b = e.target.closest('[data-step]');
      if (!b) return;
      const d = App.state.devices.find((x) => x.id === this.id);
      const c = d && d.controls.find((x) => x.key === b.dataset.step);
      if (!c) return;
      const next = Number(c.value) + Number(b.dataset.delta);
      if (next < c.min || next > c.max) { shake(b.closest('.step')); Toast.show(`${c.label} is already at its limit`, 'warn'); return; }
      App.act('/command', { id: this.id, action: 'setting', key: c.key, value: next });
    });
    $('#rUndo').onclick = () => App.act('/undo', {}, { toast: true });
    $('#rRedo').onclick = () => App.act('/redo', {}, { toast: true });
    $('#rNight').onclick = () => App.act('/scene/goodnight', {}, { toast: 'Good night scene on' });
  },
  render(s) {
    const sel = $('#remoteSel');
    const sig = s.devices.map((d) => d.id + d.name).join('|');
    if (sel._sig !== sig) {
      sel._sig = sig;
      sel.innerHTML = s.devices.map((d) => `<option value="${esc(d.id)}">${esc(d.name)} · ${esc(d.room)}</option>`).join('');
    }
    if (!s.devices.some((d) => d.id === this.id)) this.id = s.devices[0]?.id || null;
    sel.value = this.id || '';
    const d = s.devices.find((x) => x.id === this.id);

    $('#remoteScreen').innerHTML = d
      ? `<span class="s-ic">${icon(d.icon)}</span><div><b>${esc(d.name)}</b><small>${esc(summary(d))}</small></div>`
      : `<span class="s-ic">${icon('plug')}</span><div><b>No devices</b><small>Add a device first</small></div>`;

    const powerSig = d ? d.id + d.locking : '';
    const power = $('#remotePower');
    if (power._sig !== powerSig) {
      power._sig = powerSig;
      power.innerHTML = !d ? '' : d.locking
        ? `<button class="rbtn big" data-power="1">${icon('lock')}<span>Lock</span></button><button class="rbtn big" data-power="0">${icon('unlock')}<span>Unlock</span></button>`
        : `<button class="rbtn big" data-power="1">${icon('power')}<span>Turn on</span></button><button class="rbtn big" data-power="0">${icon('moon')}<span>Turn off</span></button>`;
    }
    $$('[data-power]', power).forEach((b) => b.classList.toggle('primary', d && (b.dataset.power === '1') === d.isOn));

    const ranges = d ? d.controls.filter((c) => c.kind === 'range') : [];
    syncList($('#remoteSteps'), ranges, {
      key: (c) => this.id + c.key,
      cls: () => 'step',
      html: (c) => `<span>${icon(c.key === 'temperature' ? 'ac' : c.key === 'speed' ? 'fan' : 'sun')}${esc(c.label)}</span>
        <button class="icon-btn" data-step="${c.key}" data-delta="${-c.bigStep}" title="Decrease">${icon('minus')}</button>
        <b>${esc(c.value)}${esc(c.unit)}</b>
        <button class="icon-btn" data-step="${c.key}" data-delta="${c.bigStep}" title="Increase">${icon('plus')}</button>`,
    });

    $('#rUndo').disabled = !s.undo.canUndo;
    $('#rUndo').title = s.undo.canUndo ? 'Undo: ' + s.undo.next : 'Nothing to undo';
    $('#rRedo').disabled = !s.undo.canRedo;
    syncList($('#remoteHistory'), s.history, {
      key: (h) => h.id,
      cls: (h) => (h.undone ? 'undone' : ''),
      html: (h) => `<span class="fi">${icon(h.undone ? 'undo' : 'check')}</span><div class="ft"><p>${esc(h.description)}</p><time>${h.undone ? 'Undone' : 'Done'}</time></div>`,
      empty: emptyNote('No commands yet. Press a remote button.'),
    });
  },
};

/* ---------- Smart features (Decorator) ---------- */
const Features = {
  id: null,
  reply: null,
  mount() {
    $('#featDevices').addEventListener('click', (e) => {
      const b = e.target.closest('[data-dev]');
      if (b) { this.id = b.dataset.dev; this.reply = null; this.render(App.state); }
    });
    $('#featCards').addEventListener('click', (e) => {
      const c = e.target.closest('[data-feature]');
      if (!c || !this.id) return;
      if (c.classList.contains('unavailable')) { shake(c); Toast.show('Not available for this device', 'warn'); return; }
      if (c.classList.contains('installed')) { Toast.show('Already installed', 'warn'); return; }
      App.act('/features/add', { id: this.id, key: c.dataset.feature });
    });
    $('#featReset').onclick = async () => {
      if (!this.id) return;
      if (await Modal.confirm('Remove all features?', 'The device goes back to its basic version.', 'Remove')) App.act('/features/reset', { id: this.id });
    };
    $('#featControls').addEventListener('click', (e) => {
      const b = e.target.closest('button');
      if (!b || !this.id) return;
      if (b.dataset.power) App.act('/command', { id: this.id, action: 'power', on: b.dataset.power });
      if (b.dataset.step) {
        const d = App.state.devices.find((x) => x.id === this.id);
        const c = d.controls.find((x) => x.key === b.dataset.step);
        App.act('/command', { id: this.id, action: 'setting', key: c.key, value: Math.max(c.min, Math.min(c.max, Number(c.value) + Number(b.dataset.delta))) });
      }
    });
    const panels = $('#featPanels');
    panels.addEventListener('click', (e) => {
      const b = e.target.closest('[data-fx]');
      if (!b || !this.id) return;
      const fx = b.dataset.fx;
      if (fx === 'energy-reset') App.act('/features/energy-reset', { id: this.id }, { toast: true });
      if (fx === 'sched-add') App.act('/features/schedule-add', { id: this.id, action: $('[data-sched-action]', panels).value, time: $('[data-sched-time]', panels).value }, { toast: true });
      if (fx === 'sched-in') App.act('/features/schedule-add', { id: this.id, action: b.dataset.action, seconds: 10 }, { toast: `Will turn ${b.dataset.action} in 10 seconds` });
      if (fx === 'sched-del') App.act('/features/schedule-remove', { id: this.id, entry: b.dataset.entry }, { toast: true });
      if (fx === 'voice') this.say();
    });
    panels.addEventListener('keydown', (e) => { if (e.key === 'Enter' && e.target.matches('[data-voice]')) { e.preventDefault(); this.say(); } });
    panels.addEventListener('input', (e) => { if (e.target.matches('[data-amb]')) $('[data-amb-out]', panels).textContent = e.target.value + '%'; });
    panels.addEventListener('change', (e) => {
      if (e.target.matches('[data-amb]')) App.act('/features/ambient', { id: this.id, level: e.target.value });
    });
  },
  async say() {
    const input = $('#featPanels [data-voice]');
    const text = input && input.value.trim();
    if (!text) { shake(input); return; }
    const mic = $('#featPanels .mic');
    mic.classList.add('listening');
    await new Promise((r) => setTimeout(r, 700));     // a short "listening" moment
    const r = await App.act('/features/voice', { id: this.id, text });
    mic.classList.remove('listening');
    if (r) { this.reply = { text: `“${text}” → ${r.data.reply}`, ok: r.data.ok }; input.value = ''; }
    this.render(App.state);
  },
  panel(key, d) {
    if (key === 'energy') return `<div class="fpanel"><h4>${icon('bolt')}Energy Monitor</h4>
        <div class="energy"><span class="big" data-energy>0.000</span><span class="muted">kWh used</span></div>
        <div class="meter"><i data-meter style="width:0%"></i></div>
        <p class="hint" data-draw></p>
        <button class="btn ghost small" data-fx="energy-reset">Reset counter</button></div>`;
    if (key === 'scheduling') return `<div class="fpanel"><h4>${icon('clock')}Schedules</h4>
        <div class="inline"><select data-sched-action><option value="on">Turn on</option><option value="off">Turn off</option></select>
        <input type="time" data-sched-time value="18:30"><button class="btn small" data-fx="sched-add">Add daily</button></div>
        <div class="inline"><button class="btn ghost small" data-fx="sched-in" data-action="on">On in 10 s</button>
        <button class="btn ghost small" data-fx="sched-in" data-action="off">Off in 10 s</button></div>
        <div class="feed" data-sched-list></div></div>`;
    if (key === 'voice') return `<div class="fpanel"><h4>${icon('mic')}Voice Control</h4>
        <div class="voice"><button class="mic" data-fx="voice" title="Speak">${icon('mic')}</button>
        <input data-voice placeholder='Try "set brightness to 40"'></div><div data-voice-reply></div></div>`;
    if (key === 'autobrightness') return `<div class="fpanel"><h4>${icon('sunDim')}Auto Brightness</h4>
        <label>Room light <b data-amb-out>${d.ambient ?? 30}%</b><input type="range" min="0" max="100" value="${d.ambient ?? 30}" data-amb></label>
        <p class="hint">The darker the room, the brighter the lamp.</p></div>`;
    return '';
  },
  render(s) {
    if (!s.devices.some((d) => d.id === this.id)) this.id = s.devices[0]?.id || null;
    const d = s.devices.find((x) => x.id === this.id);

    syncList($('#featDevices'), s.devices, {
      key: (x) => x.id,
      cls: () => 'chip-wrap',
      html: (x) => `<button class="chip ${x.id === this.id ? 'active' : ''}" data-dev="${esc(x.id)}">${icon(x.icon)}${esc(x.name)}</button>`,
      empty: emptyNote('No devices yet.'),
    });

    const chainHtml = !d ? '' : `<span class="link-node base">${icon(d.icon)}${esc(d.name)}</span>` +
      d.features.map((k) => { const f = s.features.find((x) => x.key === k); return `<span class="plus">+</span><span class="link-node">${icon(f.icon)}${esc(f.label)}</span>`; }).join('');
    const chain = $('#featChain');
    if (chain._h !== chainHtml) { chain.innerHTML = chainHtml; chain._h = chainHtml; }
    $('#featReset').disabled = !d || !d.features.length;

    syncList($('#featCards'), d ? s.features : [], {
      key: (f) => f.key,
      cls: () => 'tcard-slot',
      html: (f) => {
        const state = d.features.includes(f.key) ? 'installed' : d.available.includes(f.key) ? 'available' : 'unavailable';
        const foot = state === 'installed' ? `${icon('check')} Installed` : state === 'available' ? `${icon('plus')} Add` : `${icon('x')} Not for this device`;
        return `<button class="tcard ${state}" data-feature="${f.key}"><span class="tc-ic">${icon(f.icon)}</span>
          <div><h4>${esc(f.label)}</h4><p>${esc(f.description)}</p></div><span class="tc-foot">${foot}</span></button>`;
      },
      empty: emptyNote('Add a device first.'),
    });

    // device controls (the original features stay available)
    const ctl = $('#featControls');
    const ctlSig = d ? d.id + d.locking + d.controls.map((c) => c.key).join() : '';
    if (ctl._sig !== ctlSig) {
      ctl._sig = ctlSig;
      ctl.innerHTML = !d ? emptyNote('No device selected.') : `<p class="state-line" data-state></p>
        <div class="rpower">
          <button class="rbtn" data-power="1">${icon(d.locking ? 'lock' : 'power')}<span>${d.locking ? 'Lock' : 'Turn on'}</span></button>
          <button class="rbtn" data-power="0">${icon(d.locking ? 'unlock' : 'moon')}<span>${d.locking ? 'Unlock' : 'Turn off'}</span></button>
        </div>
        ${d.controls.filter((c) => c.kind === 'range').map((c) => `<div class="step"><span>${esc(c.label)}</span>
          <button class="icon-btn" data-step="${c.key}" data-delta="${-c.bigStep}">${icon('minus')}</button>
          <b data-val="${c.key}"></b>
          <button class="icon-btn" data-step="${c.key}" data-delta="${c.bigStep}">${icon('plus')}</button></div>`).join('')}`;
    }
    if (d) {
      $('[data-state]', ctl).innerHTML = `${icon(d.icon)} ${esc(summary(d))}`;
      $$('[data-val]', ctl).forEach((b) => { const c = d.controls.find((x) => x.key === b.dataset.val); b.textContent = c.value + c.unit; });
      $$('[data-power]', ctl).forEach((b) => b.classList.toggle('primary', (b.dataset.power === '1') === d.isOn));
    }

    // feature panels: rebuilt only when the set of features changes (keeps what you type)
    const panels = $('#featPanels');
    const pSig = d ? d.id + ':' + d.features.join(',') : '';
    if (panels._sig !== pSig) {
      panels._sig = pSig;
      panels.innerHTML = !d || !d.features.length ? emptyNote('Add a feature above to control it here.') : d.features.map((k) => this.panel(k, d)).join('');
    }
    if (!d) return;
    if (d.energyKwh !== undefined) {
      $('[data-energy]', panels).textContent = d.energyKwh.toFixed(3);
      $('[data-meter]', panels).style.width = Math.min(100, (d.power / 1200) * 100) + '%';
      $('[data-draw]', panels).textContent = `Using ${d.power.toFixed(1)} W right now. Simulated clock: 1 second = 1 minute.`;
    }
    if (d.schedules) {
      syncList($('[data-sched-list]', panels), d.schedules, {
        key: (e) => e.id,
        html: (e) => `<span class="fi">${icon(e.action === 'on' ? 'power' : 'moon')}</span>
          <div class="ft"><p>Turn ${e.action} ${e.time ? 'every day at ' + esc(e.time) : 'in ' + e.inSeconds + ' s'}</p></div>
          <button class="icon-btn sm" data-fx="sched-del" data-entry="${esc(e.id)}" title="Remove">${icon('x')}</button>`,
        empty: emptyNote('No schedules yet.'),
      });
    }
    const amb = $('[data-amb]', panels);
    if (amb && document.activeElement !== amb && d.ambient !== undefined) { amb.value = d.ambient; $('[data-amb-out]', panels).textContent = d.ambient + '%'; }
    const replyBox = $('[data-voice-reply]', panels);
    if (replyBox) {
      const h = this.reply ? `<div class="bubble ${this.reply.ok ? '' : 'bad'}">${esc(this.reply.text)}</div>` : '';
      if (replyBox._h !== h) { replyBox.innerHTML = h; replyBox._h = h; }
    }
  },
};

/* ---------- Activity (Observer) ---------- */
const PANEL_INFO = {
  home: { label: 'Home screen', desc: 'Keeps the home tiles and numbers up to date', icon: 'home' },
  alerts: { label: 'Pop-up alerts', desc: 'Shows a notification for every change', icon: 'bell' },
  history: { label: 'Activity history', desc: 'Writes every change to the history', icon: 'clock' },
  monitor: { label: 'Live monitor', desc: 'Streams every change to the monitor on this page', icon: 'monitor' },
};
const Activity = {
  mount() {
    $('#panelList').addEventListener('change', (e) => {
      const t = e.target;
      if (t.dataset.panel !== undefined) App.act('/panels', { index: t.dataset.panel, on: t.checked ? 1 : 0 }, { toast: true });
    });
    $('#quickList').addEventListener('change', (e) => {
      const t = e.target;
      if (t.dataset.dev) App.act('/command', { id: t.dataset.dev, action: 'power', on: t.checked ? 1 : 0 });
    });
    $('#clearHistory').onclick = async () => {
      if (await Modal.confirm('Clear history?', 'All entries in the activity history will be deleted.', 'Clear')) App.act('/activity/clear', {}, { toast: true });
    };
  },
  render(s) {
    syncList($('#monitorFeed'), s.monitor, { key: (e) => e.id, html: feedItem, empty: emptyNote('Waiting for something to happen… Try a quick switch.') });
    syncList($('#panelList'), s.panels, {
      key: (p) => p.key,
      cls: (p) => 'panel-row' + (p.connected ? '' : ' off'),
      html: (p) => {
        const info = PANEL_INFO[p.key];
        return `<span class="fi">${icon(info.icon)}</span><div class="ft"><p>${info.label}</p><small>${info.desc}</small></div>
          <span class="count" title="Updates received">${p.received}</span>
          <span class="toggle"><input type="checkbox" data-panel="${p.index}" ${p.connected ? 'checked' : ''} aria-label="${info.label}"><span></span></span>`;
      },
    });
    syncList($('#quickList'), s.devices, {
      key: (d) => d.id,
      cls: (d) => (d.isOn ? 'on' : ''),
      html: (d) => `<span class="fi">${icon(d.icon)}</span><div class="ft"><p>${esc(d.name)}</p><small>${esc(d.status)}</small></div>
        <span class="toggle"><input type="checkbox" data-dev="${esc(d.id)}" ${d.isOn ? 'checked' : ''} aria-label="${esc(d.name)}"><span></span></span>`,
      empty: emptyNote('No devices.'),
    });
    syncList($('#historyFeed'), s.activity, { key: (a) => a.id + '-' + a.time, html: feedItem, empty: emptyNote('The history is empty.') });
  },
};

/* ---------- Settings (Singleton) ---------- */
const Settings = {
  mount() {
    const form = $('#settingsForm');
    form.addEventListener('submit', (e) => e.preventDefault());
    form.addEventListener('input', (e) => {
      const out = $(`[data-out="${e.target.dataset.key}"]`, form);
      if (out) out.textContent = e.target.value + '°C';
    });
    form.addEventListener('change', (e) => {
      const el = e.target;
      if (!el.dataset.key) return;
      const value = el.type === 'checkbox' ? String(el.checked) : el.value;
      if (el.dataset.key === 'theme') App.applyTheme(value);
      App.act('/config', { key: el.dataset.key, value }, { toast: 'Saved' });
    });
    $('#sysCheck').onclick = async () => {
      const r = await App.act('/system/check', {}, { toast: true });
      if (!r) return;
      $('#sysOut').innerHTML = r.data.parts.map((p, i) => `<div style="animation-delay:${i * 80}ms">${icon(p.same ? 'check' : 'x')}<span>${esc(p.part)}</span><code>${esc(p.id)} · ${esc(p.address)}</code></div>`).join('') +
        `<div style="animation-delay:${r.data.parts.length * 80}ms">${icon('link')}<span><b>${r.data.allSame ? 'One shared configuration' : 'Different configurations!'}</b></span></div>`;
    };
    $('#resetSettings').onclick = async () => {
      if (await Modal.confirm('Reset preferences?', 'All settings go back to their default values.', 'Reset')) App.act('/config/reset', {}, { toast: true });
    };
    $('#restoreSample').onclick = async () => {
      if (await Modal.confirm('Restore the sample home?', 'All current devices are replaced by the 5 sample devices.', 'Restore')) App.act('/data/sample', {}, { toast: true });
    };
    $('#deleteAll').onclick = async () => {
      if (await Modal.confirm('Delete all devices?', 'Every device will be removed from your home.', 'Delete all')) App.act('/data/clear', {}, { toast: true });
    };
  },
  render(s) {
    $$('#settingsForm [data-key]').forEach((el) => {
      if (document.activeElement === el) return;
      const v = s.config[el.dataset.key];
      if (el.type === 'checkbox') el.checked = v === 'true'; else el.value = v;
      const out = $(`[data-out="${el.dataset.key}"]`);
      if (out) out.textContent = v + '°C';
    });
    const info = `<div><span>Configuration ID</span><b>${esc(s.configId)}</b></div>
      <div><span>Used by</span><b>Home · Notifications · Modes · Settings</b></div>`;
    const box = $('#sysInfo');
    if (box._h !== info) { box.innerHTML = info; box._h = info; }
  },
};

/* ====================================================================== APP */
const App = {
  state: null,
  page: 'home',
  pages: { home: Home, devices: Devices, modes: Modes, remote: Remote, features: Features, activity: Activity, settings: Settings },
  lastNote: null,

  async init() {
    Modal.init();
    $('#undoBtn').innerHTML = icon('undo');
    $('#redoBtn').innerHTML = icon('redo');
    $('#addBtn').innerHTML = icon('plus') + '<span>Add device</span>';
    $('#undoBtn').onclick = () => this.act('/undo', {}, { toast: true });
    $('#redoBtn').onclick = () => this.act('/redo', {}, { toast: true });
    $('#addBtn').onclick = () => { location.hash = '#devices'; setTimeout(() => $('#addCard').scrollIntoView({ behavior: 'smooth', block: 'start' }), 120); };
    $('#themeBtn').onclick = () => {
      const next = document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark';
      this.applyTheme(next);
      this.act('/config', { key: 'theme', value: next });
    };
    Object.values(this.pages).forEach((p) => p.mount());
    window.addEventListener('hashchange', () => this.route());
    await this.refresh();
    this.route();
    setInterval(() => this.refresh(), 1000);       // live updates
  },

  async refresh() {
    if (this.loading) return;
    this.loading = true;
    try {
      this.apply(await Api.state());
      $('#offline').hidden = true;
    } catch (e) {
      $('#offline').hidden = false;
    } finally {
      this.loading = false;
    }
  },

  /** Sends an action to the C++ program and shows the new state. */
  async act(path, params = {}, opts = {}) {
    try {
      const r = await Api.post(path, params);
      this.apply(r.state);
      if (opts.toast) Toast.show(opts.toast === true ? r.message : opts.toast, 'success');
      return r;
    } catch (e) {
      Toast.show(e.message, 'error');
      if (opts.shakeOnError) shake(opts.shakeOnError);
      if (this.state) this.renderPage();       // put controls back to the real state
      return null;
    }
  },

  apply(s) {
    this.state = s;
    this.applyTheme(s.config.theme);
    $('#brand').textContent = s.config.appName;
    document.title = s.config.appName;
    $('#undoBtn').disabled = !s.undo.canUndo;
    $('#undoBtn').title = s.undo.canUndo ? 'Undo: ' + s.undo.next : 'Nothing to undo';
    $('#redoBtn').disabled = !s.undo.canRedo;
    this.popNotifications(s);
    this.renderPage();
  },

  renderPage() {
    const page = this.pages[this.page];
    if (page && this.state) page.render(this.state);
  },

  /** Shows a toast for each new notification created by the C++ observers. */
  popNotifications(s) {
    const newest = s.notifications.length ? s.notifications[0].id : 0;
    if (this.lastNote === null || newest < this.lastNote) { this.lastNote = newest; return; }
    s.notifications.filter((n) => n.id > this.lastNote).slice(0, 3).reverse().forEach((n) => Toast.show(n.message, n.type));
    this.lastNote = newest;
  },

  applyTheme(theme) {
    const root = document.documentElement;
    if (root.dataset.theme !== theme) root.dataset.theme = theme;
    $('#themeLabel').textContent = theme === 'dark' ? 'Dark' : 'Light';
    const knob = $('#knob');
    if (knob.dataset.t !== theme) { knob.dataset.t = theme; knob.innerHTML = icon(theme === 'dark' ? 'moon' : 'sun'); }
  },

  route() {
    const page = (location.hash || '#home').slice(1);
    this.page = this.pages[page] ? page : 'home';
    $$('.page').forEach((p) => { p.hidden = p.id !== 'page-' + this.page; });
    $$('[data-link]').forEach((a) => a.classList.toggle('on', a.dataset.link === this.page));
    window.scrollTo(0, 0);
    this.renderPage();
    requestAnimationFrame(() => Reveal.watch());
  },
};

App.init();
