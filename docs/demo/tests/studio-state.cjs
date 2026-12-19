const assert = require('node:assert/strict');
const stateKit = require('../studio-state.js');
const engine = require('../studio-engine.js');

const {normalize, serialize, parseProject, StudioHistory, SCHEMA, PHRASE_BARS} = stateKit;

const flatPatterns = {
  kick: Array.from({length: 16}, (_, step) => step % 4 === 0),
  bass: Array.from({length: 16}, (_, step) => step % 2 === 1),
  acid: Array(16).fill(false),
  space: Array(16).fill(false),
  fx: Array(16).fill(false)
};
const flatEdits = Object.fromEntries(Object.keys(flatPatterns).map(track => [track, Array(16).fill(null)]));
flatEdits.bass[3] = {note: 40, velocity: 80};

const legacy = normalize({session: 'roll', tempo: 146, patterns: flatPatterns, noteEdits: flatEdits});
assert.equal(legacy.ok, true);
assert.equal(legacy.state.schema, SCHEMA);
assert.equal(legacy.state.patterns.bass.length, PHRASE_BARS);
assert.equal(legacy.state.patterns.bass[0].length, 16);
assert.deepEqual(legacy.state.patterns.bass[0], legacy.state.patterns.bass[3], 'Legacy patterns replicate across the 4 phrase bars');
assert.deepEqual(legacy.state.noteEdits.bass[0], legacy.state.noteEdits.bass[3]);
assert.equal(legacy.state.noteEdits.bass[1][3].note, 40);

const clamped = normalize({tempo: 999, levels: {kick: 4, bass: -1}, controls: {drive: -5, master: 400}, patterns: flatPatterns});
assert.equal(clamped.state.tempo, 170);
assert.equal(clamped.state.levels.kick, 1);
assert.equal(clamped.state.levels.bass, 0);
assert.equal(clamped.state.controls.drive, 0);
assert.equal(clamped.state.controls.master, 100);

const nested = normalize(legacy.state).state;
assert.deepEqual(nested.trackPlugins, {kick: 'Kickass', bass: 'Subich', acid: 'Skacid', space: 'Tahini', fx: 'Salat'});
assert.equal(normalize({trackPlugins: {bass: 'Skrazy', kick: 'bad folder!'}}).state.trackPlugins.bass, 'Skrazy');
assert.equal(normalize({trackPlugins: {kick: 'bad folder!'}}).state.trackPlugins.kick, 'Kickass');
nested.patterns.kick[0][0] = true;
nested.patterns.kick[1][0] = false;
nested.noteEdits.bass[0][0] = {note: 64, velocity: 50};
nested.noteEdits.bass[1][0] = null;
assert.equal(nested.patterns.kick[1][0], false, 'Editing bar 1 must not change bar 2');
assert.equal(nested.noteEdits.bass[1][0], null, 'Note edits stay in their bar');

const firstBar = engine.plan('roll', 0, 0, nested.patterns, {kick: true}, nested.noteEdits);
const secondBar = engine.plan('roll', 1, 0, nested.patterns, {kick: true}, nested.noteEdits);
assert.ok(firstBar.some(event => event.track === 'kick'), 'Bar 1 has a kick');
assert.ok(!secondBar.some(event => event.track === 'kick'), 'Bar 2 honors its own pattern');

const legacyEvents = [];
const barEvents = [];
for (let bar = 0; bar < 16; bar++) {
  for (let step = 0; step < 16; step++) {
    legacyEvents.push(engine.plan('roll', bar, step, flatPatterns, {kick: true, bass: true, acid: true, space: true, fx: true}, flatEdits));
    barEvents.push(engine.plan('roll', bar, step, legacy.state.patterns, {kick: true, bass: true, acid: true, space: true, fx: true}, legacy.state.noteEdits));
  }
}
assert.deepEqual(barEvents, legacyEvents, 'Per-bar default must render exactly like the legacy flat default');

const nestedEdited = JSON.parse(JSON.stringify(legacy.state));
nestedEdited.patterns.bass[0][0] = true;
nestedEdited.noteEdits.bass[0][0] = {note: 36, velocity: 90};
const bar0 = engine.plan('roll', 0, 0, nestedEdited.patterns, {bass: true}, nestedEdited.noteEdits)[0];
const bar1 = engine.plan('roll', 1, 0, nestedEdited.patterns, {bass: true}, nestedEdited.noteEdits)[0];
assert.equal(bar0.note, 36);
assert.notEqual(bar1?.note, 36, 'An edited note in bar 1 must not leak into bar 2');

legacy.state.trackPlugins.bass = 'Skrazy';
const project = serialize(legacy.state);
const roundTrip = parseProject(project);
assert.equal(roundTrip.ok, true);
assert.deepEqual(roundTrip.state.patterns, legacy.state.patterns);
assert.deepEqual(roundTrip.state.noteEdits, legacy.state.noteEdits);
assert.equal(roundTrip.state.trackPlugins.bass, 'Skrazy');

assert.equal(parseProject('{not json').ok, false);
assert.equal(parseProject(JSON.stringify({app: 'other'})).ok, false);
assert.equal(parseProject(JSON.stringify({app: 'skazi-studio', schema: 'skazi-studio/99', state: {}})).ok, false);
assert.equal(parseProject(JSON.stringify({app: 'skazi-studio', schema: SCHEMA, state: {tempo: 200}})).state.tempo, 170);

const history = new StudioHistory(50);
let current = normalize({...legacy.state, patterns: nested.patterns}).state;
function edit(mutator, label = 'Edit') {
  history.capture(current.session, label, current);
  mutator(current);
  return history.commit(current.session, current);
}
assert.equal(history.canUndo(current.session), false);
assert.equal(edit(value => { value.patterns.kick[0][0] = !value.patterns.kick[0][0]; }, 'Bar 1 step 1'), true);
assert.equal(history.canUndo(current.session), true);
assert.equal(edit(value => { value.patterns.kick[0][0] = value.patterns.kick[0][0]; }, 'No-op'), false, 'A no-op is not pushed');
const previous = history.peekUndo(current.session);
assert.equal(previous.label, 'Bar 1 step 1');
const undone = history.undo(current.session, current);
assert.ok(undone);
current = normalize(undone.state).state;
assert.equal(history.canRedo(current.session), true);
const redone = history.redo(current.session, current);
assert.ok(redone);
current = normalize(redone.state).state;
assert.equal(history.canRedo(current.session), false);

history.capture(current.session, 'Tempo', current);
current.tempo = 150;
history.commit(current.session, current);
assert.equal(history.peekUndo(current.session).label, 'Tempo');
history.capture('acid', 'Session Acid', current);
current.session = 'acid';
history.commit('acid', current);
assert.equal(history.canUndo('acid'), true, 'Sessions keep separate histories');
assert.equal(history.canUndo(current.session), true);

for (let index = 0; index < 60; index++) {
  history.capture('roll', 'Edit ' + index, current);
  current.tempo = 80 + index % 80;
  history.commit('roll', current);
}
let undos = 0;
while (history.canUndo('roll') && undos < 60) {
  history.undo('roll', current);
  undos++;
}
assert.ok(undos <= 50, 'History is capped at 50 entries');

console.log('PASS: schema, legacy migration, limits, project round-trip, corrupt input, history and bar isolation');
