/* Painted backdrops: crossfade, slow drift, pointer parallax, and a small canvas of gulls, glints and lamps.
   Coordinates are pixels in the original painting (1344 x 756 unless noted). */
const Scenes = (() => {
  const W = 1344, H = 756;
  const S = {
    ocean:      { sun: [500, 385, 240, 330], gulls: 5 },
    channel:    { sun: [815, 190, 150, 330], gulls: 5, beams: [[424, 131]], lamps: [[546, 308, 26], [798, 531, 34]] },
    charttable: { sun: [430, 250, 130, 170], gulls: 4, lamps: [[111, 272, 26], [720, 250, 16]] },
    galleon:    { sun: [345, 290, 160, 380], gulls: 4, beams: [[1187, 190]], lamps: [[974, 398, 20], [1042, 401, 26]] },
    lighthouse: { sun: [885, 390, 170, 280], gulls: 6, beams: [[463, 132]] },
    harbour:    { sun: [965, 228, 150, 340], gulls: 5, beams: [[632, 118]], lamps: [[691, 655, 34], [1029, 556, 30], [1003, 366, 18]] },
    oldmap:     { gulls: 0, dust: 16 },
    cabin:      { sun: [865, 290, 110, 60], gulls: 2, lamps: [[893, 512, 90], [434, 205, 52], [281, 264, 34], [1203, 254, 34]], dust: 22 },
    quay:       { w: 735, h: 929, gulls: 3, sun: [330, 640, 330, 190], lamps: [[277, 370, 24], [664, 832, 28]] },
    market:     { w: 736, h: 1102, gulls: 3, sun: [260, 830, 160, 170], lamps: [[417, 458, 40], [131, 440, 18]] }
  };
  // On a tall screen the two portrait paintings fill it better.
  const TALL = { docks: 'quay', bookings: 'market' };
  const VIEW = { home: ['ocean', 'channel'], plan: ['charttable'], build: ['galleon'], bookings: ['lighthouse'], docks: ['harbour'], network: ['oldmap'], filters: ['cabin'] };
  const root = document.getElementById('scenes'), calm = matchMedia('(prefers-reduced-motion:reduce)');
  const made = {}; let now = null, view = 'home', turn, px = 0, py = 0, tx = 0, ty = 0;
  const rnd = (a, b) => a + Math.random() * (b - a);

  function make(k) {
    if (made[k]) return made[k];
    const s = S[k], w = s.w || W, h = s.h || H, el = document.createElement('div');
    el.className = 'scene';
    el.innerHTML = `<div class="pic"><div><img src="art/${k}.webp" alt="" width="${w}" height="${h}"><canvas width="${w}" height="${h}"></canvas></div></div>`;
    root.append(el);
    const o = made[k] = { s, w, h, el, pic: el.firstChild, cx: el.querySelector('canvas').getContext('2d') };
    o.birds = Array.from({ length: s.gulls }, () => ({ x: rnd(0, w), y: rnd(.05, .36) * h, v: rnd(9, 22) * (Math.random() < .5 ? -1 : 1), z: rnd(5, 13), p: rnd(0, 6) }));
    o.glints = s.sun ? Array.from({ length: 46 }, () => { const t = Math.random(); return { x: s.sun[0] + rnd(-1, 1) * s.sun[2] * (.25 + t * .75), y: s.sun[1] + t * s.sun[3], l: 4 + t * 20, p: rnd(0, 6), f: rnd(.6, 1.7) }; }) : [];
    o.dust = Array.from({ length: s.dust || 0 }, () => ({ x: rnd(0, w), y: rnd(0, h), v: rnd(3, 9), r: rnd(.8, 2.2), p: rnd(0, 6) }));
    size(o); return o;
  }
  function size(o) {
    const k = Math.max(innerWidth / o.w, innerHeight / o.h) * 1.03;
    o.pic.style.width = o.w * k + 'px'; o.pic.style.height = o.h * k + 'px';
    move(o);
  }
  function move(o) { o.pic.style.transform = `translate(calc(-50% + ${(-px * 14).toFixed(1)}px),calc(-50% + ${(-py * 9).toFixed(1)}px))`; }
  function swap(k) {
    if (now && now.k === k) return;
    const o = make(k); o.k = k; void o.el.offsetWidth;
    if (now) now.el.classList.remove('on');
    o.el.classList.add('on'); now = o; draw(performance.now());
  }
  function show(v) {
    view = v; clearInterval(turn);
    const tall = innerHeight > innerWidth * 1.15, list = tall && TALL[v] ? [TALL[v]] : VIEW[v];
    let i = 0; swap(list[0]);
    if (list.length > 1 && !calm.matches) turn = setInterval(() => swap(list[++i % list.length]), 15000);
  }

  function draw(ms) {
    const { cx: c, s, w, h, birds, glints, dust } = now, t = ms / 1000;
    c.clearRect(0, 0, w, h);
    c.lineCap = 'round';
    for (const g of glints) {
      const a = Math.sin(t * g.f + g.p); if (a < .1) continue;
      c.strokeStyle = `rgba(255,240,196,${a * .8})`; c.lineWidth = 1.6;
      c.beginPath(); c.moveTo(g.x - g.l * a, g.y); c.quadraticCurveTo(g.x, g.y - 1.6, g.x + g.l * a, g.y); c.stroke();
    }
    for (const [x, y] of s.beams || []) {              // lighthouse sweep, narrow when it points at us
      const a = t * .42, r = 620;
      for (const q of [a, a + Math.PI]) {
        const dx = Math.cos(q) * r, sp = 20 + Math.abs(Math.sin(q)) * 55, g = c.createLinearGradient(x, y, x + dx, y);
        g.addColorStop(0, 'rgba(255,236,170,.5)'); g.addColorStop(1, 'rgba(255,236,170,0)');
        c.fillStyle = g; c.beginPath(); c.moveTo(x, y - 3); c.lineTo(x + dx, y - sp); c.lineTo(x + dx, y + sp * .6); c.lineTo(x, y + 3); c.fill();
      }
      glow(c, x, y, 34, .55 + .35 * Math.abs(Math.sin(a)));
    }
    (s.lamps || []).forEach(([x, y, r], i) => glow(c, x, y, r, .38 + .1 * Math.sin(t * 2.3 + i) + .06 * Math.sin(t * 7.1 + i * 3)));
    for (const b of birds) {
      const x = ((b.x + b.v * t) % (w + 80) + w + 80) % (w + 80) - 40, y = b.y + Math.sin(t * .4 + b.p) * 14;
      const f = Math.sin(t * 5 + b.p) * Math.max(0, Math.sin(t * .5 + b.p)) * .55 + .35, z = b.z;
      c.lineWidth = z / 5; c.strokeStyle = 'rgba(48,38,58,.85)'; c.beginPath();
      c.moveTo(x - z * 1.7, y - z * f); c.quadraticCurveTo(x - z * .7, y - z * f * 1.3, x, y);
      c.quadraticCurveTo(x + z * .7, y - z * f * 1.3, x + z * 1.7, y - z * f); c.stroke();
    }
    c.fillStyle = 'rgba(255,232,180,.6)';
    for (const d of dust) { const y = ((d.y - d.v * t) % h + h) % h; c.beginPath(); c.arc(d.x + Math.sin(t * .3 + d.p) * 22, y, d.r, 0, 7); c.fill(); }
  }
  function glow(c, x, y, r, a) {
    const g = c.createRadialGradient(x, y, 0, x, y, r); g.addColorStop(0, `rgba(255,222,140,${a})`); g.addColorStop(1, 'rgba(255,200,110,0)');
    c.fillStyle = g; c.fillRect(x - r, y - r, r * 2, r * 2);
  }
  let last = 0;
  function loop(ms) {
    requestAnimationFrame(loop);
    if (!now || calm.matches || ms - last < 32) return; last = ms;   // 30 frames a second is plenty for this
    if (Math.abs(tx - px) + Math.abs(ty - py) > .003) { px += (tx - px) * .06; py += (ty - py) * .06; move(now); }
    draw(ms);
  }
  addEventListener('pointermove', e => { if (e.pointerType === 'mouse') { tx = e.clientX / innerWidth * 2 - 1; ty = e.clientY / innerHeight * 2 - 1; } }, { passive: true });
  let rs; addEventListener('resize', () => { Object.values(made).forEach(size); clearTimeout(rs); rs = setTimeout(() => show(view), 200); });
  requestAnimationFrame(loop);
  return { show };
})();
