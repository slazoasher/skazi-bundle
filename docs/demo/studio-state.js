/* SKAZI Studio state: schema, normalization, project files and per-session history. */
(function (root) {
  'use strict';
  const SCHEMA = 'skazi-studio/v1';
  const TRACKS = ['kick', 'bass', 'acid', 'space', 'fx'];
  const PHRASE_BARS = 4;
  const STEPS = 16;
  const SESSIONS = ['roll', 'acid', 'minimal'];
  const DEFAULT_TEMPO = 146;
  const DEFAULT_TRACK_PLUGINS = {kick: 'Kickass', bass: 'Subich', acid: 'Skacid', space: 'Tahini', fx: 'Salat'};
  const FOLDER_PATTERN = /^[A-Za-z0-9-]{1,40}$/;

  const clamp = (value, min, max, fallback) => {
    const number = Number(value);
    return Number.isFinite(number) ? Math.min(max, Math.max(min, number)) : fallback;
  };
  const clone = value => JSON.parse(JSON.stringify(value));
  const isNestedBars = value => Array.isArray(value) && Array.isArray(value[0]);
  const emptyNotes = () => Array(STEPS).fill(null);

  function normalizeBar(value, fill) {
    const bar = Array.isArray(value) ? value.slice(0, STEPS) : [];
    while (bar.length < STEPS) bar.push(fill);
    return bar;
  }

  function toBars(value, fill) {
    if (isNestedBars(value)) {
      const bars = value.slice(0, PHRASE_BARS).map(bar => normalizeBar(bar, fill));
      while (bars.length < PHRASE_BARS) bars.push(normalizeBar(value[0], fill));
      return bars;
    }
    const bar = normalizeBar(value, fill);
    return [bar, bar.slice(), bar.slice(), bar.slice()];
  }

  function normalizeNote(note) {
    if (!note || typeof note !== 'object') return null;
    const clean = {};
    if (note.note !== undefined) clean.note = Math.round(clamp(note.note, 24, 96, 57));
    if (note.velocity !== undefined) clean.velocity = Math.round(clamp(note.velocity, 1, 100, 90));
    if (note.length !== undefined) clean.length = Math.round(clamp(note.length, 25, 175, 100));
    if (note.accent !== undefined) clean.accent = Boolean(note.accent);
    if (note.slide !== undefined) clean.slide = Boolean(note.slide);
    return Object.keys(clean).length ? clean : null;
  }

  function normalizeNoteBars(value) {
    const bars = toBars(value, null);
    return bars.map(bar => bar.map(normalizeNote));
  }

  function normalizePatterns(value) {
    const source = value && typeof value === 'object' ? value : {};
    return Object.fromEntries(TRACKS.map(track => {
      const bars = toBars(source[track], false);
      return [track, bars.map(bar => bar.map(Boolean))];
    }));
  }

  function normalizeTrackSettings(value) {
    const source = value && typeof value === 'object' ? value : {};
    return Object.fromEntries(Object.entries(source).filter(([key]) => TRACKS.includes(key)).map(([key, setting]) => {
      const clean = {};
      if (setting && typeof setting === 'object') {
        if (setting.tune !== undefined) clean.tune = clamp(setting.tune, -24, 24, 0);
        if (setting.gate !== undefined) clean.gate = clamp(setting.gate, 0, 200, 100);
        if (setting.send !== undefined) clean.send = clamp(setting.send, 0, 100, 32);
        if (setting.feedback !== undefined) clean.feedback = clamp(setting.feedback, 0, 100, 31);
        if (setting.pan !== undefined) clean.pan = clamp(setting.pan, -100, 100, 0);
      }
      return [key, clean];
    }));
  }

  function normalize(raw) {
    if (!raw || typeof raw !== 'object') return {ok: false, state: null, error: 'The session data is not an object.'};
    if (raw.schema && raw.schema !== SCHEMA && !/^skazi-studio\/\d+$/.test(raw.schema)) {
      return {ok: false, state: null, error: 'This project uses an unsupported schema.'};
    }
    const session = SESSIONS.includes(raw.session) ? raw.session : 'roll';
    const patterns = normalizePatterns(raw.patterns);
    const layers = raw.layers && typeof raw.layers === 'object' ? raw.layers : {};
    const levels = raw.levels && typeof raw.levels === 'object' ? raw.levels : {};
    const controls = raw.controls && typeof raw.controls === 'object' ? raw.controls : {};
    const solo = Array.isArray(raw.solo) ? raw.solo.filter(track => TRACKS.includes(track)) : [];
    const selected = raw.selected && typeof raw.selected === 'object' ? raw.selected : {};
    const state = {
      schema: SCHEMA,
      savedAt: typeof raw.savedAt === 'string' ? raw.savedAt : new Date().toISOString(),
      session,
      tempo: Math.round(clamp(raw.tempo, 80, 170, DEFAULT_TEMPO)),
      patterns,
      noteEdits: Object.fromEntries(TRACKS.map(track => {
        const source = raw.noteEdits && typeof raw.noteEdits === 'object' ? raw.noteEdits[track] : null;
        return [track, normalizeNoteBars(source)];
      })),
      layers: Object.fromEntries(TRACKS.map(track => [track, layers[track] === undefined ? track !== 'acid' && track !== 'space' && track !== 'fx' : Boolean(layers[track])])),
      levels: Object.fromEntries(TRACKS.map(track => [track, clamp(levels[track], 0, 1, .8)])),
      controls: {
        drive: clamp(controls.drive, 0, 100, 28),
        tone: clamp(controls.tone, 0, 100, 54),
        space: clamp(controls.space, 0, 100, 32),
        master: clamp(controls.master, 0, 100, 65)
      },
      trackSettings: normalizeTrackSettings(raw.trackSettings),
      trackPlugins: Object.fromEntries(TRACKS.map(track => {
        const value = raw.trackPlugins && typeof raw.trackPlugins === 'object' ? raw.trackPlugins[track] : null;
        return [track, typeof value === 'string' && FOLDER_PATTERN.test(value) ? value : DEFAULT_TRACK_PLUGINS[track]];
      })),
      solo,
      selected: {
        track: TRACKS.includes(selected.track) ? selected.track : 'bass',
        bar: Math.round(clamp(selected.bar, 0, PHRASE_BARS - 1, 0)),
        panel: ['pattern', 'mixer', 'sound', 'plugins'].includes(selected.panel) ? selected.panel : 'pattern'
      }
    };
    return {ok: true, state, error: ''};
  }

  function createDefault(session = 'roll') {
    const tempos = {roll: 146, acid: 146, minimal: 132};
    return normalize({session, tempo: tempos[session] || DEFAULT_TEMPO}).state;
  }

  function cloneState(state) {
    const copy = clone(state);
    copy.savedAt = new Date().toISOString();
    return copy;
  }

  function projectDocument(state) {
    const normalized = normalize(state);
    const value = normalized.ok ? normalized.state : state;
    return {app: 'skazi-studio', schema: SCHEMA, savedAt: new Date().toISOString(), state: value};
  }

  function serialize(state) {
    return JSON.stringify(projectDocument(state), null, 2);
  }

  function parseProject(text) {
    let document;
    try {
      document = typeof text === 'string' ? JSON.parse(text) : text;
    } catch (error) {
      return {ok: false, state: null, error: 'This file is not valid JSON.'};
    }
    if (!document || typeof document !== 'object') return {ok: false, state: null, error: 'This file does not contain a studio project.'};
    if (document.app && document.app !== 'skazi-studio') return {ok: false, state: null, error: 'This is not a SKAZI Studio project.'};
    if (document.schema && document.schema !== SCHEMA) {
      const match = /^skazi-studio\/(\d+)$/.exec(document.schema);
      if (!match) return {ok: false, state: null, error: 'This project uses an unsupported schema.'};
      if (Number(match[1]) > 1) return {ok: false, state: null, error: 'This project was made by a newer version of SKAZI Studio.'};
    }
    const result = normalize(document.state || document);
    if (result.ok) result.state.savedAt = typeof document.savedAt === 'string' ? document.savedAt : result.state.savedAt;
    return result;
  }

  function snapshotSignature(state) {
    return JSON.stringify([state.session, state.tempo, state.patterns, state.noteEdits, state.layers, state.levels, state.controls, state.trackSettings, state.trackPlugins, state.solo]);
  }

  class StudioHistory {
    constructor(limit = 50) {
      this.limit = limit;
      this.sessions = new Map();
    }
    stacks(session) {
      if (!this.sessions.has(session)) this.sessions.set(session, {past: [], future: [], pending: null});
      return this.sessions.get(session);
    }
    capture(session, label, state) {
      this.stacks(session).pending = {label: label || 'Edit', signature: snapshotSignature(state), state: clone(state)};
    }
    cancel(session) {
      this.stacks(session).pending = null;
    }
    commit(session, state) {
      const stack = this.stacks(session);
      const pending = stack.pending;
      stack.pending = null;
      if (!pending) return false;
      if (pending.signature === snapshotSignature(state)) return false;
      stack.past.push({label: pending.label, state: pending.state});
      if (stack.past.length > this.limit) stack.past.shift();
      stack.future.length = 0;
      return true;
    }
    undo(session, state) {
      const stack = this.stacks(session);
      const previous = stack.past.pop();
      if (!previous) return null;
      stack.future.push({label: previous.label || 'Edit', state: clone(state)});
      return previous;
    }
    redo(session, state) {
      const stack = this.stacks(session);
      const next = stack.future.pop();
      if (!next) return null;
      stack.past.push({label: next.label || 'Edit', state: clone(state)});
      return next;
    }
    canUndo(session) {
      return this.stacks(session).past.length > 0;
    }
    canRedo(session) {
      return this.stacks(session).future.length > 0;
    }
    peekUndo(session) {
      const stack = this.stacks(session);
      return stack.past[stack.past.length - 1] || null;
    }
    peekRedo(session) {
      const stack = this.stacks(session);
      return stack.future[stack.future.length - 1] || null;
    }
    clear(session) {
      this.sessions.delete(session);
    }
  }

  const api = {SCHEMA, TRACKS, PHRASE_BARS, STEPS, SESSIONS, DEFAULT_TEMPO, DEFAULT_TRACK_PLUGINS, normalize, createDefault, cloneState, projectDocument, serialize, parseProject, snapshotSignature, StudioHistory};
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  else root.SkaziStudioState = api;
})(typeof window !== 'undefined' ? window : globalThis);
