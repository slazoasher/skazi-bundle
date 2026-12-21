const assert = require('node:assert/strict');
const engine = require('../studio-engine.js');
const midi = require('../studio-midi.js');

function text(bytes, offset, length) {
  return String.fromCharCode(...new Uint8Array(bytes).subarray(offset, offset + length));
}

function parseFile(buffer) {
  const bytes = new Uint8Array(buffer);
  const view = new DataView(buffer);
  assert.equal(text(bytes, 0, 4), 'MThd');
  assert.equal(view.getUint32(4), 6);
  const format = view.getUint16(8);
  const tracks = view.getUint16(10);
  const division = view.getUint16(12);
  let offset = 14;
  const chunks = [];
  while (offset < bytes.length) {
    assert.equal(text(bytes, offset, 4), 'MTrk');
    const length = view.getUint32(offset + 4);
    chunks.push(bytes.subarray(offset + 8, offset + 8 + length));
    offset += 8 + length;
  }
  assert.equal(offset, bytes.length);
  assert.equal(chunks.length, tracks);
  return {format, tracks, division, chunks};
}

function readEvents(data) {
  let index = 0;
  let tick = 0;
  const events = [];
  const vlq = () => {
    let value = 0;
    let byte;
    do { byte = data[index++]; value = (value << 7) | (byte & 0x7f); } while (byte & 0x80);
    return value;
  };
  while (index < data.length) {
    tick += vlq();
    const status = data[index++];
    if (status === 0xff) {
      const type = data[index++];
      const length = vlq();
      const payload = Array.from(data.slice(index, index + length));
      index += length;
      events.push({tick, meta: type, payload});
    } else {
      const type = status & 0xf0;
      const channel = status & 0x0f;
      const note = data[index++];
      const velocity = data[index++];
      events.push({tick, type, channel, note, velocity});
    }
  }
  return events;
}

const patterns = {acid: Array(16).fill(true)};
const edits = {acid: Array(16).fill(null)};
edits.acid[4] = {note: 60, velocity: 35, length: 50};
const file = parseFile(midi.encode({session: 'acid', tempo: 120, bars: 1, patterns, layers: {acid: true}, noteEdits: edits}));
assert.equal(file.format, 1, 'SMF format 1');
assert.equal(file.division, 480, '480 PPQ');
assert.equal(file.tracks, 2, 'conductor track plus the active acid track');

const conductor = readEvents(file.chunks[0]);
const tempoEvent = conductor.find(event => event.meta === 0x51);
assert.deepEqual(tempoEvent.payload, [0x07, 0xa1, 0x20], '120 BPM tempo meta event');
const signature = conductor.find(event => event.meta === 0x58);
assert.deepEqual(signature.payload, [4, 2, 24, 8], '4/4 time signature');
assert.equal(conductor[conductor.length - 1].meta, 0x2f, 'conductor ends with end-of-track');

const notes = readEvents(file.chunks[1]);
const nameEvent = notes.find(event => event.meta === 0x03);
assert.equal(String.fromCharCode(...nameEvent.payload), 'Acid', 'track name is written');
const ons = notes.filter(event => event.type === 0x90);
const offs = notes.filter(event => event.type === 0x80);
assert.equal(ons.length, 16, 'one note per 16th step');
assert.equal(offs.length, 16, 'every note has a matching note-off');
assert.ok(ons.every(event => event.channel === 1), 'acid uses MIDI channel 2');
assert.ok(ons.every(event => event.velocity >= 1 && event.velocity <= 127), 'velocities stay in MIDI range');
const editedOn = ons.find(event => event.tick === 480);
assert.equal(editedOn.note, 60, 'note edit pitch reaches MIDI');
assert.equal(editedOn.velocity, 44, 'note edit velocity reaches MIDI');
const editedOff = offs.find(event => event.tick === 720 && event.note === 60);
assert.ok(editedOff, 'note edit length sets the note-off tick');

const silent = parseFile(midi.encode({session: 'acid', tempo: 146, bars: 1, patterns: {}, layers: {}, noteEdits: {}}));
assert.equal(silent.tracks, 1, 'inactive layers produce no instrument tracks');
const silentTempo = readEvents(silent.chunks[0]).find(event => event.meta === 0x51);
assert.equal((silentTempo.payload[0] << 16) | (silentTempo.payload[1] << 8) | silentTempo.payload[2], Math.round(60000000 / 146));

const twoBars = parseFile(midi.encode({session: 'acid', tempo: 132, bars: 2, patterns, layers: {acid: true}}));
assert.equal(readEvents(twoBars.chunks[1]).filter(event => event.type === 0x90).length, 32, 'bars are rendered end to end');
assert.equal(midi.encode({session: 'roll'}, engine).byteLength > 0, true, 'explicit engine injection works');

console.log('PASS: MIDI export header, tempo, time signature, tracks, channels, note edits and bar expansion');
