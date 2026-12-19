const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const voices = require('../plugin-voices.js');
const plugins = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'plugins.json'), 'utf8'));
const families = new Set();
for (const plugin of plugins) {
  const profile = voices.profile(plugin.folder);
  assert.equal(profile.name, plugin.folder, plugin.folder + ' profile is keyed to its folder');
  assert.ok(Number.isFinite(profile.note) && profile.note >= 24 && profile.note <= 96, plugin.folder + ' note range');
  assert.ok(Number.isFinite(profile.cutoff) && profile.cutoff >= 100 && profile.cutoff <= 9000, plugin.folder + ' cutoff range');
  assert.ok(Number.isFinite(profile.q) && profile.q >= 0.5 && profile.q <= 24, plugin.folder + ' resonance range');
  assert.ok(profile.duration >= 0.2 && profile.duration <= 2, plugin.folder + ' duration range');
  assert.ok(['sine', 'triangle', 'sawtooth', 'square'].includes(profile.wave), plugin.folder + ' waveform');
  families.add(profile.family);
}
assert.ok(families.size >= 8, 'multiple voice families are represented');
assert.equal(voices.profile('not-a-plugin').family, 'bell', 'unknown folders fall back safely');
assert.equal(voices.available(), false, 'Node has no AudioContext');
assert.equal(voices.play('Kickass', 33), null, 'play is a safe no-op without Web Audio');
console.log('PASS: 27 plugin voice profiles, ranges, families and no-audio fallback');
