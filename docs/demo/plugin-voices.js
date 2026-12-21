/* Browser audition voices for the 27 plugins in the studio rack.
   These are website-created Web Audio sketches, not the native VST3/AU DSP. */
(function (root) {
  'use strict';
  const FAMILY_DEFAULTS = {
    kick: {wave: 'sine', cutoff: 1800, q: 1, detune: 0, attack: 0.002, duration: 0.38, noise: 0.18},
    bass: {wave: 'sawtooth', cutoff: 520, q: 4, detune: 4, attack: 0.006, duration: 0.48, sub: 0.35},
    acid: {wave: 'sawtooth', cutoff: 880, q: 13, detune: 0, attack: 0.004, duration: 0.4},
    lead: {wave: 'sawtooth', cutoff: 1900, q: 5, detune: 9, attack: 0.012, duration: 0.55},
    pluck: {wave: 'triangle', cutoff: 2300, q: 3, detune: 5, attack: 0.003, duration: 0.34},
    pad: {wave: 'sawtooth', cutoff: 1500, q: 2, detune: 12, attack: 0.16, duration: 1.2},
    space: {wave: 'triangle', cutoff: 1700, q: 4, detune: 15, attack: 0.22, duration: 1.4},
    robot: {wave: 'square', cutoff: 1300, q: 8, detune: 0, attack: 0.02, duration: 0.55},
    bell: {wave: 'sine', cutoff: 4200, q: 1, detune: 0, attack: 0.003, duration: 0.8},
    fx: {wave: 'sawtooth', cutoff: 1200, q: 7, detune: 11, attack: 0.015, duration: 0.42, noise: 0.12}
  };
  const PROFILES = {
    Skrazy: {family: 'fx', note: 69, cutoff: 1500, duration: 0.32},
    STB33: {family: 'acid', note: 45, cutoff: 760, q: 15},
    Skabotic: {family: 'robot', note: 57, cutoff: 1100, q: 10},
    Skazilayzer: {family: 'bell', note: 72, cutoff: 5200},
    Skatom: {family: 'fx', note: 55, cutoff: 980, q: 9, noise: 0.22},
    Skyz: {family: 'pad', note: 60, cutoff: 2100, detune: 16},
    Skazon: {family: 'pad', note: 55, cutoff: 1300, detune: 9},
    Squalizer: {family: 'fx', note: 60, cutoff: 1500, q: 4},
    Skverb: {family: 'space', note: 60, cutoff: 2400, detune: 18},
    Bully: {family: 'bass', note: 36, cutoff: 760, q: 6},
    'SKAZI-Synth': {family: 'lead', note: 57, cutoff: 2200, detune: 13},
    Bamba: {family: 'fx', note: 60, cutoff: 900, q: 5, noise: 0.3, duration: 0.7},
    Tahini: {family: 'space', note: 60, cutoff: 2000, detune: 14, duration: 1.5},
    TBON303: {family: 'acid', note: 45, cutoff: 1020, q: 16},
    Salat: {family: 'fx', note: 60, cutoff: 1700, q: 8, noise: 0.18},
    MidiGod: {family: 'pluck', note: 60, cutoff: 2600, q: 2},
    Kickass: {family: 'kick', note: 33, cutoff: 2300, noise: 0.22},
    Subich: {family: 'bass', note: 33, cutoff: 470, q: 5, sub: 0.45},
    Shaksuka: {family: 'fx', note: 60, cutoff: 1100, q: 6, noise: 0.28},
    PitaPump: {family: 'fx', note: 48, cutoff: 650, q: 3, duration: 0.6},
    Zhug: {family: 'bass', note: 40, cutoff: 1400, q: 3, wave: 'square'},
    FilterFish: {family: 'space', note: 55, cutoff: 1100, q: 11, detune: 5},
    Kube: {family: 'lead', note: 50, cutoff: 1600, detune: 7},
    Quazi: {family: 'lead', note: 45, cutoff: 1200, detune: 4, wave: 'square'},
    Skacid: {family: 'acid', note: 45, cutoff: 900, q: 14},
    Skilter: {family: 'space', note: 55, cutoff: 2300, q: 9, detune: 8},
    Skwide: {family: 'pad', note: 60, cutoff: 1900, detune: 20}
  };

  function profile(folder) {
    const entry = PROFILES[folder] || PROFILES.Skazilayzer;
    return Object.assign({folder, name: folder}, FAMILY_DEFAULTS[entry.family], entry);
  }

  let context = null;
  let master = null;
  const active = new Set();

  function ensureContext() {
    if (context) return context;
    const Audio = root.AudioContext || root.webkitAudioContext;
    if (!Audio) return null;
    context = new Audio();
    master = context.createGain();
    master.gain.value = 0.5;
    const compressor = context.createDynamicsCompressor();
    compressor.threshold.value = -14;
    compressor.knee.value = 12;
    compressor.ratio.value = 4;
    compressor.attack.value = 0.004;
    compressor.release.value = 0.2;
    master.connect(compressor);
    compressor.connect(context.destination);
    return context;
  }

  function schedule(c, destination, p, note, t, duration, velocity, live) {
    const end = t + duration;
    const bus = c.createGain();
    bus.gain.value = velocity * 0.55;
    bus.connect(destination);

    const filter = c.createBiquadFilter();
    filter.type = p.family === 'kick' ? 'lowpass' : p.family === 'fx' || p.family === 'robot' ? 'bandpass' : 'lowpass';
    filter.frequency.setValueAtTime(p.cutoff, t);
    filter.Q.value = p.q;
    if (p.family === 'acid' || p.family === 'robot' || p.family === 'fx' || p.family === 'bell') {
      filter.frequency.setValueAtTime(Math.min(9000, p.cutoff * 2.2), t);
      filter.frequency.exponentialRampToValueAtTime(Math.max(90, p.cutoff * 0.7), end);
    } else if (p.family === 'bass' || p.family === 'lead' || p.family === 'pluck') {
      filter.frequency.setValueAtTime(Math.min(7000, p.cutoff * 1.6), t);
      filter.frequency.exponentialRampToValueAtTime(Math.max(100, p.cutoff * 0.65), end);
    }
    const amp = c.createGain();
    amp.gain.setValueAtTime(0.0001, t);
    amp.gain.linearRampToValueAtTime(1, t + p.attack);
    if (p.family === 'pad' || p.family === 'space') {
      amp.gain.setValueAtTime(1, t + Math.min(duration * 0.45, 0.5));
      amp.gain.exponentialRampToValueAtTime(0.001, end);
    } else {
      amp.gain.exponentialRampToValueAtTime(0.001, end);
    }
    filter.connect(amp);
    amp.connect(bus);

    const hz = 440 * Math.pow(2, (note - 69) / 12);
    const oscillators = [];
    const startOsc = (type, frequency, gain, detune) => {
      const osc = c.createOscillator();
      osc.type = type;
      osc.frequency.setValueAtTime(Math.max(20, frequency), t);
      if (detune) osc.detune.setValueAtTime(detune, t);
      const g = c.createGain();
      g.gain.value = gain;
      osc.connect(g);
      g.connect(filter);
      osc.start(t);
      osc.stop(end + 0.12);
      oscillators.push(osc);
      return osc;
    };

    if (p.family === 'kick') {
      const osc = startOsc('sine', hz * 3.2, 0.9);
      osc.frequency.exponentialRampToValueAtTime(Math.max(35, hz), t + 0.075);
      startOsc('sine', hz * 0.5, 0.35);
    } else if (p.family === 'bass') {
      startOsc(p.wave, hz, 0.42);
      startOsc('sine', hz / 2, p.sub || 0.3);
      startOsc('square', hz * 0.5, 0.12);
    } else if (p.family === 'acid') {
      startOsc(p.wave, hz, 0.36);
      startOsc('square', hz * 0.5, 0.14);
    } else if (p.family === 'lead' || p.family === 'pluck') {
      startOsc(p.wave, hz, 0.28, -Math.abs(p.detune));
      startOsc(p.wave, hz, 0.28, Math.abs(p.detune));
      startOsc('triangle', hz * 0.5, 0.14);
    } else if (p.family === 'pad' || p.family === 'space') {
      startOsc('sawtooth', hz, 0.18, -Math.abs(p.detune));
      startOsc('sawtooth', hz, 0.18, Math.abs(p.detune));
      startOsc('triangle', hz * 2, 0.09, 3);
    } else if (p.family === 'robot') {
      startOsc(p.wave, hz, 0.3);
      startOsc('square', hz * 1.5, 0.16, 7);
    } else if (p.family === 'bell') {
      startOsc('sine', hz, 0.32);
      startOsc('sine', hz * 2.01, 0.16);
      startOsc('triangle', hz * 3.02, 0.09);
    } else {
      startOsc(p.wave, hz, 0.22);
      startOsc(p.wave, hz * 1.5, 0.12, p.detune || 0);
    }

    if (p.noise) {
      const noiseLength = Math.max(1, Math.floor(c.sampleRate * Math.min(duration, 0.35)));
      const buffer = c.createBuffer(1, noiseLength, c.sampleRate);
      const data = buffer.getChannelData(0);
      for (let i = 0; i < noiseLength; i++) data[i] = Math.random() * 2 - 1;
      const noise = c.createBufferSource();
      noise.buffer = buffer;
      const noiseGain = c.createGain();
      noiseGain.gain.setValueAtTime(p.noise * velocity, t);
      noiseGain.gain.exponentialRampToValueAtTime(0.0001, t + Math.min(duration, 0.3));
      noise.connect(noiseGain);
      noiseGain.connect(p.family === 'kick' ? bus : filter);
      noise.start(t);
      noise.stop(t + Math.min(duration, 0.35) + 0.02);
    }

    if (p.family === 'space' || p.family === 'pad') {
      const delay = c.createDelay(0.6);
      delay.delayTime.value = 0.24;
      const feedback = c.createGain();
      feedback.gain.value = 0.24;
      const wet = c.createGain();
      wet.gain.value = 0.2;
      bus.connect(delay);
      delay.connect(feedback);
      feedback.connect(delay);
      delay.connect(wet);
      wet.connect(destination);
    }

    const handle = {
      folder: p.folder,
      note,
      stop() {
        try {
          const now = c.currentTime;
          bus.gain.cancelScheduledValues(now);
          bus.gain.setTargetAtTime(0, now, 0.04);
          for (const osc of oscillators) {
            try { osc.stop(now + 0.12); } catch {}
          }
        } catch {}
        if (live) active.delete(handle);
      }
    };
    if (live) {
      active.add(handle);
      setTimeout(() => active.delete(handle), (duration + 0.3) * 1000);
    }
    return handle;
  }

  function play(folder, midi, options) {
    const c = ensureContext();
    if (!c) return null;
    if (c.state === 'suspended') c.resume().catch(() => {});
    const p = profile(folder);
    const note = Number.isFinite(Number(midi)) ? Number(midi) : p.note;
    const duration = (options && options.duration) || p.duration || 0.5;
    const velocity = (options && options.velocity) || 0.8;
    return schedule(c, master, p, note, c.currentTime + 0.01, duration, velocity, true);
  }

  function playOn(c, destination, folder, midi, when, options) {
    if (!c || !destination) return null;
    const p = profile(folder);
    const note = Number.isFinite(Number(midi)) ? Number(midi) : p.note;
    const duration = (options && options.duration) || p.duration || 0.5;
    const velocity = (options && options.velocity) || 0.8;
    const start = Number.isFinite(Number(when)) ? Math.max(0, Number(when)) : c.currentTime + 0.01;
    return schedule(c, destination, p, note, start, duration, velocity, false);
  }

  function stopAll() {
    for (const handle of [...active]) handle.stop();
  }

  function available() {
    return Boolean(root.AudioContext || root.webkitAudioContext);
  }

  const api = {profile, profiles: PROFILES, play, playOn, stopAll, available};
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  else root.SkaziPluginVoices = api;
})(typeof window !== 'undefined' ? window : globalThis);
