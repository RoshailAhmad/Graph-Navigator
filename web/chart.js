/* The sea chart: an endless Mercator map with ports, lanes and a ship that sails the chosen route. */
const PORT_LABEL = p => p.replace(/([a-z])([A-Z])/g, '$1 $2');
const Chart = (() => {
  const NS = 'http://www.w3.org/2000/svg', D2R = Math.PI / 180;
  const my = lat => Math.log(Math.tan(Math.PI / 4 + lat * D2R / 2)) / D2R;
  const TOP = my(69), BOT = my(-47), FULL = TOP - BOT;
  const calm = matchMedia('(prefers-reduced-motion:reduce)');
  const at = {}; for (const p in PORT_AT) at[p] = [PORT_AT[p][0], -my(PORT_AT[p][1])];
  const el = document.createElement('div'); el.className = 'chart';
  const grat = []; for (let x = -540; x <= 540; x += 30) grat.push(`M${x} -400V400`);
  for (const l of [-40, -20, 0, 20, 40, 60]) grat.push(`M-540 ${-my(l)}H540`);
  el.innerHTML = `<svg class="lay base" aria-hidden="true"><defs><path id="land" vector-effect="non-scaling-stroke" d="${LAND}"/></defs>
    <path class="grat" d="${grat.join('')}"/>${[-360, 0, 360].map(o => `<use href="#land" x="${o}" class="shore"/><use href="#land" x="${o}" class="land"/>`).join('')}
    <g class="lanes"></g></svg><svg class="lay top" role="group" aria-label="Sea chart of ports and routes"><g class="track"></g><g class="hits"></g><g class="ports"></g><g class="boat"></g></svg>
    <svg class="rose" viewBox="0 0 64 64" aria-hidden="true"><circle cx="32" cy="32" r="21" fill="#fdf6e6"/><path d="M32 3l5 24-5 5-5-5z" fill="#c8431f"/><path d="M32 61l5-24-5-5-5 5zM3 32l24-5 5 5-5 5zM61 32l-24-5-5 5 5 5z" fill="#0d3b43"/></svg>
    <div class="zoom"><button type="button" class="icon" data-z="in" aria-label="Zoom in"><svg><use href="#i-plus"/></svg></button><button type="button" class="icon" data-z="out" aria-label="Zoom out"><svg><use href="#i-minus"/></svg></button><button type="button" class="icon" data-z="fit" aria-label="Fit route"><svg><use href="#i-fit"/></svg></button></div>
    <div class="log"><button type="button" class="icon" aria-label="Sail it again" hidden><svg><use href="#i-play"/></svg></button><p hidden></p></div>`;
  const $ = q => el.querySelector(q), base = $('.base'), svg = $('.top'), gL = $('.lanes'), gT = $('.track'), gH = $('.hits'), gP = $('.ports'), gB = $('.boat'), log = $('.log p'), again = $('.log button');
  let fitW = 0, cx = 20, cy = -20, w = 360, goal = null, anim = 0, active = [], sail = null, tip = null, onPort = null, fleet = [], netOn = false;

  const ports = [];
  for (const o of [-360, 0, 360]) for (const p in at) {
    const g = document.createElementNS(NS, 'g'); g.setAttribute('class', 'port');
    g.innerHTML = `<circle class="area" r="15"/><circle r="4.5"/><text x="9" y="5">${PORT_LABEL(p)}</text>`;
    g.addEventListener('click', e => { e.stopPropagation(); if (!moved && onPort) onPort(p, e); });
    gP.append(g); ports.push({ p, g, t: g.lastChild, x: at[p][0] + o, y: at[p][1], n: PORT_LABEL(p).length });
  }

  function lane(a, b) {                                  // points from a to b, in chart degrees
    const f = LANES[a + '|' + b], r = f || [...(LANES[b + '|' + a] || [])].reverse();
    const pts = r.length ? r.map(([x, y]) => [x, -y]) : [at[a], at[b]];
    const s = at[a][0] - pts[0][0]; return pts.map(([x, y]) => [x + s, y]);
  }
  function track(stops) {                                // chain lanes so the line never jumps at the date line
    let off = 0; const legs = [];
    stops.slice(1).forEach((b, i) => {
      const pts = lane(stops[i], b).map(([x, y]) => [x + off, y]);
      legs.push(pts); off = pts[pts.length - 1][0] - at[b][0];
    });
    const xs = legs.flat().map(p => p[0]), mid = xs.length ? (Math.min(...xs) + Math.max(...xs)) / 2 : 0, k = -Math.round(mid / 360) * 360;
    return legs.map(l => l.map(([x, y]) => [x + k, y]));
  }
  const d = pts => 'M' + pts.map(p => p[0].toFixed(2) + ' ' + p[1].toFixed(2)).join('L');

  /* View */
  const box = () => el.clientWidth > 60 && el.clientHeight > 60 ? [el.clientWidth - 16, el.clientHeight - 16] : [700, 460];
  function clamp() {
    const [bw, bh] = box(), max = Math.min(360, Math.max(FULL * bw / bh, fitW)); w = Math.max(9, Math.min(max, w));
    const h = w * bh / bw; cy = Math.max(-TOP + h / 2, Math.min(-BOT - h / 2, cy));
    if (h > FULL) cy = -(TOP + BOT) / 2;
    if (!sail && !anim) cx = ((cx + 180) % 360 + 360) % 360 - 180; else cx = Math.max(-360, Math.min(360, cx));
  }
  function paint() {
    clamp(); const [bw, bh] = box(), h = w * bh / bw, u = w / bw;
    const vb = `${cx - w / 2} ${cy - h / 2} ${w} ${h}`; svg.setAttribute('viewBox', vb); base.setAttribute('viewBox', vb);
    const used = [[bw - 56, 0, bw, 160], [0, 0, 74, 74]], L = cx - w / 2, R = cx + w / 2, sorted = active.length ? [...ports].sort((a, b) => active.includes(b.p) - active.includes(a.p)) : ports;
    for (const q of ports) if (q.x > L && q.x < R) { const x = (q.x - L) / u, y = (q.y - cy + h / 2) / u; used.push([x - 5, y - 5, x + 5, y + 5]); }
    for (const q of sorted) {
      const sx = (q.x - L) / u, sy = (q.y - cy + h / 2) / u, vis = q.x > L - 4 && q.x < R + 4;
      q.g.style.display = vis ? '' : 'none'; if (!vis) continue;
      q.g.setAttribute('transform', `translate(${q.x} ${q.y}) scale(${u})`);
      const act = active.includes(q.p), tw = q.n * (act ? 9 : 7.4) + 12;
      let ok = false;
      for (const side of [1, -1]) {
        const x0 = side > 0 ? sx + 6 : sx - 6 - tw, b = [x0, sy - 10, x0 + tw, sy + 10];
        if (b[0] < 2 || b[2] > bw - 2) continue;
        if (used.some(v => b[0] < v[2] && b[2] > v[0] && b[1] < v[3] && b[3] > v[1])) continue;
        used.push(b); ok = true; q.t.setAttribute('x', side * 9); q.t.setAttribute('text-anchor', side > 0 ? 'start' : 'end'); break;
      }
      q.t.style.display = ok ? '' : 'none';
    }
    boat(); hideTip();
  }
  function fly(x, y, ww, ms = 1300) {
    cancelAnimationFrame(anim); goal = [x, y, ww];
    if (calm.matches || !el.isConnected) { cx = x; cy = y; w = ww; anim = 0; return paint(); }
    const a = [cx, cy, w]; if (x - a[0] > 180) a[0] += 360; else if (x - a[0] < -180) a[0] -= 360;
    const t0 = performance.now();
    (function f(t) {
      const k = Math.max(0, Math.min(1, (t - t0) / ms)), e = k < .5 ? 4 * k ** 3 : 1 - (2 - 2 * k) ** 3 / 2;
      cx = a[0] + (x - a[0]) * e; cy = a[1] + (y - a[1]) * e; w = a[2] * (ww / a[2]) ** e;
      anim = k < 1 ? requestAnimationFrame(f) : 0; paint();
    })(t0);
  }
  function fit(pts) {
    const xs = pts.map(p => p[0]), ys = pts.map(p => p[1]), x0 = Math.min(...xs), x1 = Math.max(...xs), y0 = Math.min(...ys), y1 = Math.max(...ys), [bw, bh] = box();
    // Keep the route clear of the buttons on the right and the log at the foot
    const l = 34, r = 78, t = 34, f = 66, ww = Math.max(22, (x1 - x0) * bw / (bw - l - r), (y1 - y0) * bw / (bh - t - f)), u = ww / bw; fitW = ww;
    fly((x0 + x1) / 2 + (r - l) / 2 * u, (y0 + y1) / 2 + (f - t) / 2 * u, ww);
  }

  /* Ship */
  const SHIP = '<g><use href="#ship" x="-22" y="-32" width="44" height="37"/></g>';
  function boat() {
    if (sail && sail.pos) { const u = w / box()[0]; gB.setAttribute('transform', `translate(${sail.pos[0]} ${sail.pos[1]}) scale(${sail.flip * u} ${u})`); }
  }
  function measure(pts) { const s = [0]; for (let i = 1; i < pts.length; i++) s.push(s[i - 1] + Math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1])); return s; }
  function pointAt(pts, s, q) { let i = 1; while (i < s.length - 1 && s[i] < q) i++; const k = (q - s[i - 1]) / (s[i] - s[i - 1] || 1), a = pts[i - 1], b = pts[i]; return [a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k, i, b[0] - a[0]]; }
  function voyage(legs, onLeg) {
    if (sail) cancelAnimationFrame(sail.raf);
    const pts = legs.flat(), s = measure(pts), ends = []; let n = 0; legs.forEach(l => { n += l.length; ends.push(s[n - 1]); });
    const total = s[s.length - 1], ms = Math.min(15000, 3500 + legs.length * 2200), done = gT.querySelectorAll('.halo,.trail');
    const me = sail = { flip: 1, pos: pts[0], leg: -1 }; gB.innerHTML = SHIP; again.hidden = calm.matches;
    const put = q => {
      const [x, y, i, dx] = pointAt(pts, s, q); me.pos = [x, y]; if (Math.abs(dx) > .02) me.flip = dx < 0 ? 1 : -1;
      const path = d([...pts.slice(0, i), [x, y]]); done.forEach(p => p.setAttribute('d', path));
      const l = Math.min(legs.length - 1, ends.findIndex(e => q <= e + 1e-6)); if (l !== me.leg) { me.leg = l; onLeg(l); }
      boat();
    };
    if (calm.matches) { put(total); return; }
    let t0 = 0;
    (function f(t) {
      if (me !== sail) return; t0 = t0 || t; const k = Math.max(0, Math.min(1, (t - t0 - 700) / ms));
      put(total * (k < .5 ? 2 * k * k : 1 - (2 - 2 * k) ** 2 / 2));
      if (k < 1) me.raf = requestAnimationFrame(f);
    })(performance.now());
  }

  function clear() {
    if (sail) cancelAnimationFrame(sail.raf); sail = null; gB.innerHTML = gT.innerHTML = gH.innerHTML = gL.innerHTML = ''; log.hidden = again.hidden = true; fleet = []; netOn = false;
  }
  function mark(list) {
    active = list; ports.forEach(q => { const a = list.includes(q.p); q.g.classList.toggle('act', a); const r = q.g.querySelector('.ring'); if (a && !r) q.g.insertAdjacentHTML('afterbegin', '<circle class="ring" r="6"/>'); else if (!a && r) r.remove(); });
  }
  function say(s) { log.hidden = !s; log.textContent = s || ''; }
  function hit(pts, html) {
    const p = document.createElementNS(NS, 'path'); p.setAttribute('class', 'hit'); p.setAttribute('d', d(pts));
    p.addEventListener('pointermove', e => { if (!pan) showTip(html, e); }); p.addEventListener('pointerleave', () => { if (tip && !tip.dataset.keep) hideTip(); });
    p.addEventListener('click', e => { e.stopPropagation(); showTip(html, e); }); gH.append(p);
  }
  function showTip(html, e, keep) {
    hideTip(); tip = document.createElement('div'); tip.className = 'tip'; tip.innerHTML = html; if (keep) tip.dataset.keep = 1; else tip.style.pointerEvents = 'none';
    el.append(tip); const r = el.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
    tip.style.left = Math.max(6, Math.min(r.width - tip.offsetWidth - 22, x + 14)) + 'px';
    tip.style.top = Math.max(6, y + tip.offsetHeight + 34 > r.height ? y - tip.offsetHeight - 24 : y + 14) + 'px'; return tip;
  }
  function hideTip() { if (tip) { tip.remove(); tip = null; } }

  /* Pan and zoom */
  let pan = null, moved = false; const fingers = new Map();
  svg.addEventListener('pointerdown', e => { fingers.set(e.pointerId, e); moved = false; cancelAnimationFrame(anim); anim = 0; pan = { x: e.clientX, y: e.clientY, cx, cy, w, gap: 0 }; });
  addEventListener('pointermove', e => {
    if (!pan || !fingers.has(e.pointerId)) return; fingers.set(e.pointerId, e);
    const u = pan.w / box()[0];
    if (fingers.size === 2) {
      const [a, b] = [...fingers.values()], gap = Math.hypot(a.clientX - b.clientX, a.clientY - b.clientY);
      if (!pan.gap) { pan.gap = gap; pan.w = w; } w = pan.w * pan.gap / gap; moved = true; return paint();
    }
    const dx = e.clientX - pan.x, dy = e.clientY - pan.y; if (!moved && Math.hypot(dx, dy) < 5) return;
    moved = true; svg.classList.add('drag'); cx = pan.cx - dx * u; cy = pan.cy - dy * u; paint();
  });
  const up = e => { fingers.delete(e.pointerId); if (!fingers.size) { pan = null; svg.classList.remove('drag'); } };
  addEventListener('pointerup', up); addEventListener('pointercancel', up);
  svg.addEventListener('click', hideTip);
  svg.addEventListener('wheel', e => { if (!e.ctrlKey && !e.metaKey) return; e.preventDefault(); w *= Math.exp(e.deltaY * .004); paint(); }, { passive: false });
  el.querySelector('.zoom').addEventListener('click', e => { const b = e.target.closest('button'); if (!b) return; const z = b.dataset.z; z === 'fit' ? home() : fly(cx, cy, w * (z === 'in' ? .55 : 1.8), 450); });
  let bounds = null; const home = () => bounds ? fit(bounds) : fly(20, -22, 360);
  let replay = null; again.addEventListener('click', () => replay && replay());
  const ro = new ResizeObserver(() => { if (el.isConnected) { if (goal && !pan) bounds ? fit(bounds) : paint(); else paint(); } }); ro.observe(el);

  /* Public views */
  function route({ legs, others = [], tips = [], lines = [], onLeg = () => {} }) {
    clear(); const stops = [legs[0].from, ...legs.map(l => l.to)], t = track(stops);
    const same = new Set(legs.map(l => l.from + l.to));
    for (const [a, b] of others) if (!same.has(a + b)) for (const o of [-360, 0, 360]) gL.insertAdjacentHTML('beforeend', `<path class="lane" d="${d(track([a, b])[0].map(([x, y]) => [x + o, y]))}"/>`);
    t.forEach((pts, i) => { gT.insertAdjacentHTML('beforeend', `<path class="${legs[i].bad ? 'bad' : 'ahead'}" d="${d(pts)}"/>`); hit(pts, tips[i]); });
    gT.insertAdjacentHTML('beforeend', '<path class="halo"/><path class="trail"/>');
    mark([...new Set(stops)]); bounds = t.flat(); fit(bounds);
    replay = () => voyage(t, l => { say(lines[l]); onLeg(l); });
    if (legs.some(l => l.bad)) { gT.querySelectorAll('.halo,.trail').forEach(p => p.remove()); say(lines[0]); } else replay();
  }
  function blank(list, msg) { clear(); mark(list); bounds = list.length > 1 ? track(list).flat() : null; bounds ? fit(bounds) : home(); say(msg); }
  let netKey = null;
  function network(items) {                              // [{from,to,on,html}]
    clear(); mark([]); bounds = null; netOn = true;
    items.forEach(it => { it.pts = track([it.from, it.to])[0]; });
    gL.innerHTML = [...items].sort((a, b) => a.on - b.on).map(it => `<path class="net${it.on ? '' : ' off'}" d="${d(it.pts)}"/>` + (it.pts.some(p => p[0] > 180) ? `<path class="net${it.on ? '' : ' off'}" d="${d(it.pts.map(([x, y]) => [x - 360, y]))}"/>` : it.pts.some(p => p[0] < -180) ? `<path class="net${it.on ? '' : ' off'}" d="${d(it.pts.map(([x, y]) => [x + 360, y]))}"/>` : '')).join('');
    items.filter(i => i.on).forEach(it => hit(it.pts, it.html));
    if (!calm.matches) {                                 // a few small ships keep the lanes alive
      const on = items.filter(i => i.on); fleet = Array.from({ length: Math.min(9, on.length) }, (_, i) => { const it = on[i * 7 % on.length]; return { pts: it.pts, s: measure(it.pts), q: Math.random() }; });
      gB.removeAttribute('transform'); gB.innerHTML = fleet.map(() => `<g><use href="#ship" x="-13" y="-19" width="26" height="22"/></g>`).join(''); let last = 0;
      const mine = fleet; (function f(t) {
        if (fleet !== mine) return; requestAnimationFrame(f); if (!el.isConnected || !last) { last = t; } const dt = Math.min(60, t - last); last = t; const u = w / box()[0];
        mine.forEach((b, i) => { const L = b.s[b.s.length - 1]; b.q = (b.q + dt * .0035 / L) % 1; const p = pointAt(b.pts, b.s, b.q * L); b.f = Math.abs(p[3]) > .02 ? (p[3] < 0 ? 1 : -1) : b.f || 1; gB.children[i].setAttribute('transform', `translate(${p[0] > 180 ? p[0] - 360 : p[0]} ${p[1]}) scale(${b.f * u} ${u})`); });
      })(performance.now());
    }
    fly(20, -22, 360, 900);
  }
  return { el, route, blank, network, showTip, hideTip, set onPort(f) { onPort = f; }, mount(slot) { slot.append(el); paint(); } };
})();
