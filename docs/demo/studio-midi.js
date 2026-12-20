'use strict';
(function(root) {
  const TRACK_ORDER = ['kick', 'bass', 'acid', 'space', 'fx'];
  const TRACK_NAMES = { kick: 'Kick', bass: 'Bass', acid: 'Acid', space: 'Space', fx: 'Movement' };
  const TRACK_CHANNELS = { kick: 9, bass: 0, acid: 1, space: 2, fx: 3 };
  const PPQ = 480;
  const STEP_TICKS = PPQ / 4;

  function vlq(value) {
    let n = Math.max(0, Math.round(value));
    const bytes = [n & 0x7f];
    n >>>= 7;
    while (n > 0) { bytes.unshift((n & 0x7f) | 0x80); n >>>= 7; }
    return bytes;
  }

  function chunk(type, data) {
    const bytes = new Uint8Array(8 + data.length);
    for (let i = 0; i < 4; i++) bytes[i] = type.charCodeAt(i);
    bytes[4] = (data.length >>> 24) & 0xff;
    bytes[5] = (data.length >>> 16) & 0xff;
    bytes[6] = (data.length >>> 8) & 0xff;
    bytes[7] = data.length & 0xff;
    bytes.set(data, 8);
    return bytes;
  }

  function trackData(events) {
    const out = [];
    let previous = 0;
    for (const event of events) {
      const delta = Math.max(0, event.tick - previous);
      previous = event.tick;
      out.push(...vlq(delta), ...event.bytes);
    }
    out.push(0, 0xff, 0x2f, 0x00);
    return Uint8Array.from(out);
  }

  function encode(snapshot, studio) {
    const engine = studio || root.SkaziStudio || (typeof require === 'function' ? require('./studio-engine.js') : null);
    if (!engine) throw new Error('SKAZI Studio engine is unavailable');
    if (!snapshot || !snapshot.session) throw new Error('A studio session snapshot is required');
    const tempo = Math.max(1, Math.round(snapshot.tempo || 120));
    const bars = snapshot.bars ?? engine.barsFor(snapshot.session);
    const patterns = snapshot.patterns || {};
    const layers = snapshot.layers || {};
    const edits = snapshot.noteEdits || {};
    const tracks = [];
    for (const track of TRACK_ORDER) {
      const channel = TRACK_CHANNELS[track];
      const events = [];
      for (let bar = 0; bar < bars; bar++) {
        for (let step = 0; step < 16; step++) {
          for (const event of engine.plan(snapshot.session, bar, step, patterns, layers, edits)) {
            if (event.track !== track) continue;
            const start = Math.round((bar * 16 + step) * STEP_TICKS);
            const duration = Math.max(1, Math.round(event.length * PPQ));
            const note = Math.max(0, Math.min(127, Math.round(event.note)));
            const velocity = Math.max(1, Math.min(127, Math.round(event.velocity * 127)));
            events.push({ tick: start, order: 1, bytes: [0x90 | channel, note, velocity] });
            events.push({ tick: start + duration, order: 0, bytes: [0x80 | channel, note, 0] });
          }
        }
      }
      if (!events.length) continue;
      events.sort((a, b) => a.tick - b.tick || a.order - b.order);
      const name = new TextEncoder().encode(TRACK_NAMES[track]);
      const meta = [
        { tick: 0, bytes: [0xff, 0x03, ...vlq(name.length), ...name] },
        ...events.map(event => ({ tick: event.tick, bytes: event.bytes }))
      ];
      tracks.push(trackData(meta));
    }
    const microseconds = Math.round(60000000 / tempo);
    const conductor = trackData([
      { tick: 0, bytes: [0xff, 0x51, 0x03, (microseconds >> 16) & 0xff, (microseconds >> 8) & 0xff, microseconds & 0xff] },
      { tick: 0, bytes: [0xff, 0x58, 0x04, 0x04, 0x02, 0x18, 0x08] }
    ]);
    const allTracks = [conductor, ...tracks];
    const header = new Uint8Array(14);
    header.set([0x4d, 0x54, 0x68, 0x64, 0, 0, 0, 6, 0, 1], 0);
    header[10] = (allTracks.length >> 8) & 0xff;
    header[11] = allTracks.length & 0xff;
    header[12] = (PPQ >> 8) & 0xff;
    header[13] = PPQ & 0xff;
    const chunks = allTracks.map(data => chunk('MTrk', data));
    const total = header.length + chunks.reduce((sum, bytes) => sum + bytes.length, 0);
    const file = new Uint8Array(total);
    let offset = 0;
    for (const part of [header, ...chunks]) { file.set(part, offset); offset += part.length; }
    return file.buffer;
  }

  const api = { encode };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  else root.SkaziMidi = api;
})(typeof window !== 'undefined' ? window : globalThis);
