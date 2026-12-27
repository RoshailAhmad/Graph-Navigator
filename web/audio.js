/* Calm harbour sound, made live in the browser: slow harp and pads, sea swell, soft UI sounds.
   No audio files, so nothing to license or download. */
const Sound = (() => {
  let ac, out, music, sea, fx, verb, timer, next = 0, step = 0, started = false;
  const level = { music: .55, sea: .5, fx: .6 };
  const hz = n => 440 * 2 ** ((n - 69) / 12);
  // D major, open voicings: I, vi, IV, I/3, ii, IV, V, I
  const CHORDS = [[38,57,62,66,69],[47,54,62,66,69],[43,55,59,62,69],[42,57,62,69,74],[40,55,59,64,71],[43,59,62,66,71],[45,52,57,61,64],[38,57,62,66,74]];
  const TUNE = [74,76,78,81,83,86];
  const BEAT = 60 / 54;

  function noise(sec, ctx) {
    const b = ctx.createBuffer(2, sec * ctx.sampleRate, ctx.sampleRate);
    for (let c = 0; c < 2; c++) {
      const d = b.getChannelData(c); let p = 0;
      for (let i = 0; i < d.length; i++) { p = .985 * p + .015 * (Math.random() * 2 - 1); d[i] = p * 7; }
      const n = ctx.sampleRate / 2 | 0;               // blend the ends so the loop has no click
      for (let i = 0; i < n; i++) { const k = i / n; d[d.length - n + i] = d[d.length - n + i] * (1 - k) + d[i] * k; }
    }
    return b;
  }
  function gain(v, to) { const g = ac.createGain(); g.gain.value = v; g.connect(to); return g; }

  function build(ctx) {
    ac = ctx;
    const lim = ac.createDynamicsCompressor(); lim.threshold.value = -12; lim.ratio.value = 6; lim.connect(ac.destination);
    out = gain(0, lim);
    music = gain(level.music, out); sea = gain(level.sea, out); fx = gain(level.fx, out);
    verb = ac.createConvolver();
    const len = 3.6 * ac.sampleRate, ir = ac.createBuffer(2, len, ac.sampleRate);
    for (let c = 0; c < 2; c++) { const d = ir.getChannelData(c); for (let i = 0; i < len; i++) d[i] = (Math.random() * 2 - 1) * (1 - i / len) ** 3.2; }
    verb.buffer = ir; verb.connect(gain(.32, music));

    // Two swells of filtered noise, breathing at different speeds
    const buf = noise(9, ac);
    [[420, .09, .55, 0], [1300, .061, .16, 3]].forEach(([freq, rate, vol, off]) => {
      const s = ac.createBufferSource(); s.buffer = buf; s.loop = true;
      const f = ac.createBiquadFilter(); f.type = 'lowpass'; f.frequency.value = freq;
      const g = gain(vol * .6, sea), l = ac.createOscillator(), lg = ac.createGain();
      l.frequency.value = rate; lg.gain.value = vol * .4; l.connect(lg).connect(g.gain); l.start();
      s.connect(f).connect(g); s.start(0, off);
    });
  }

  function pluck(n, t, v = .16, to = music) {           // soft harp
    [[1, 1, 2.8], [2, .28, 1.4], [3, .09, .7]].forEach(([m, a, d]) => {
      const o = ac.createOscillator(), g = ac.createGain();
      o.type = 'sine'; o.frequency.value = hz(n) * m;
      g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(v * a, t + .012);
      g.gain.exponentialRampToValueAtTime(.0001, t + d);
      o.connect(g); g.connect(to); if (to === music) g.connect(verb);
      o.start(t); o.stop(t + d + .05);
    });
  }
  function pad(n, t, dur) {
    [-4, 4].forEach(c => {
      const o = ac.createOscillator(), f = ac.createBiquadFilter(), g = ac.createGain();
      o.type = 'triangle'; o.frequency.value = hz(n); o.detune.value = c;
      f.type = 'lowpass'; f.frequency.value = 700;
      g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(.028, t + dur * .4); g.gain.linearRampToValueAtTime(0, t + dur * 1.25);
      o.connect(f).connect(g); g.connect(music); g.connect(verb); o.start(t); o.stop(t + dur * 1.3);
    });
  }
  function bar(t) {
    const c = CHORDS[step++ % CHORDS.length], dur = BEAT * 6;
    c.slice(0, 4).forEach(n => pad(n, t, dur));
    pluck(c[0], t, .2);
    [1, 2, 3, 4, 3].forEach((k, i) => { if (Math.random() < .86) pluck(c[k], t + BEAT * (i + 1) + Math.random() * .03, .1 + Math.random() * .04); });
    if (step > 2 && Math.random() < .7) {               // a phrase that wanders by neighbouring notes
      let k = Math.random() * TUNE.length | 0;
      for (let b = 0; b < 3; b++) { pluck(TUNE[k], t + BEAT * (1.5 + b * 1.5), .085); k = Math.max(0, Math.min(5, k + (Math.random() < .5 ? -1 : 1))); }
    }
    return dur;
  }
  function schedule() { while (next < ac.currentTime + 1.5) next += bar(next); }

  function start() {
    if (!started) {
      const C = self.AudioContext || self.webkitAudioContext; if (!C) return false;
      build(new C()); started = true; next = ac.currentTime + .3;
    }
    ac.resume(); if (next < ac.currentTime) next = ac.currentTime + .2;
    clearInterval(timer); timer = setInterval(schedule, 400); schedule();
    out.gain.cancelScheduledValues(ac.currentTime); out.gain.setTargetAtTime(.9, ac.currentTime, 1.2);
    return true;
  }
  function stop() {
    if (!started) return; clearInterval(timer);
    out.gain.cancelScheduledValues(ac.currentTime); out.gain.setTargetAtTime(0, ac.currentTime, .25);
    setTimeout(() => { if (!api.on) ac.suspend(); }, 1400);
  }
  function whoosh(t, dur, v, f0, f1) {
    const s = ac.createBufferSource(); s.buffer = noise(dur, ac);
    const f = ac.createBiquadFilter(), g = ac.createGain(); f.type = 'bandpass'; f.Q.value = .6;
    f.frequency.setValueAtTime(f0, t); f.frequency.linearRampToValueAtTime(f1, t + dur * .45); f.frequency.linearRampToValueAtTime(f0, t + dur);
    g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(v, t + dur * .4); g.gain.linearRampToValueAtTime(0, t + dur);
    s.connect(f).connect(g).connect(fx); s.start(t);
  }
  const FX = {
    tap(t) {                                            // water drop
      const o = ac.createOscillator(), g = ac.createGain();
      o.frequency.setValueAtTime(420, t); o.frequency.exponentialRampToValueAtTime(880, t + .07);
      g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(.14, t + .008); g.gain.exponentialRampToValueAtTime(.0001, t + .16);
      o.connect(g).connect(fx); o.start(t); o.stop(t + .2);
    },
    pick(t) { pluck(78, t, .13, fx); pluck(81, t + .08, .1, fx); },
    wave(t) { whoosh(t, 2.2, .9, 300, 1300); },
    turn(t) { whoosh(t, .9, .4, 500, 1100); },
    bell(t) { [74, 78, 81, 86].forEach((n, i) => pluck(n, t + i * .13, .15, fx)); },
    horn(t) {                                           // a ship far out, not a truck
      [98, 147].forEach((f, i) => {
        const o = ac.createOscillator(), l = ac.createBiquadFilter(), g = ac.createGain();
        o.type = 'sawtooth'; o.frequency.value = f; l.type = 'lowpass'; l.frequency.value = 340;
        g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(.13 - i * .05, t + .35); g.gain.setValueAtTime(.13 - i * .05, t + 1.1); g.gain.linearRampToValueAtTime(0, t + 1.9);
        o.connect(l).connect(g); g.connect(fx); g.connect(verb); o.start(t); o.stop(t + 2);
      });
    },
    low(t) { pluck(50, t, .2, fx); pluck(49, t + .12, .14, fx); }
  };
  const api = {
    on: false,
    toggle(v = !api.on) { api.on = v; if (v) api.on = start(); else stop(); return api.on; },
    set(k, v) { level[k] = v; if (started) ({ music, sea, fx })[k].gain.setTargetAtTime(v, ac.currentTime, .08); },
    level,
    play(name) { if (api.on && ac.state === 'running') FX[name](ac.currentTime + .01); },
    async _render(sec) {                                // used only to test levels offline
      const c = new OfflineAudioContext(2, sec * 44100, 44100); build(c); out.gain.value = .9;
      let t = .1; while (t < sec) t += bar(t);
      Object.values(FX).forEach((f, i) => f(4 + i * 3)); return c.startRendering();
    }
  };
  document.addEventListener('visibilitychange', () => { if (started && api.on) document.hidden ? ac.suspend() : ac.resume(); });
  return api;
})();
