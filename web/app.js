/* Views and controls. */
{
const $ = q => document.querySelector(q), id = q => document.getElementById(q);
const esc = s => String(s).replace(/[&<>"']/g, c => '&#' + c.charCodeAt(0) + ';');
const ico = n => `<svg aria-hidden="true"><use href="#i-${n}"/></svg>`;
const G = new Graph(VOYAGES), PORTS = [...G.ports.keys()].sort(), CARRIERS = [...new Set(G.voyages.map(v => v.carrier))].sort();
const P = PORT_LABEL, C = c => ({ CMA_CGM: 'CMA CGM', HapagLloyd: 'Hapag-Lloyd', MaerskLine: 'Maersk Line', YangMing: 'Yang Ming' })[c] || c;
const REGIONS = {
  'East Asia': ['HongKong', 'Shanghai', 'Tokyo', 'Osaka', 'Busan'], 'Southeast Asia': ['Singapore', 'Jakarta', 'Manila'], 'South Asia': ['Mumbai', 'Colombo', 'Karachi', 'Chittagong'],
  'Gulf and Red Sea': ['Dubai', 'AbuDhabi', 'Doha', 'Jeddah'], 'Mediterranean': ['Istanbul', 'Alexandria', 'Athens', 'Genoa', 'Marseille'],
  'Northern Europe': ['Lisbon', 'Hamburg', 'Rotterdam', 'Antwerp', 'London', 'Dublin', 'Oslo', 'Copenhagen', 'Stockholm', 'Helsinki'], 'Africa': ['Durban', 'CapeTown', 'PortLouis'], 'Australia': ['Sydney', 'Melbourne'], 'Americas': ['NewYork', 'Montreal', 'LosAngeles', 'Vancouver']
};
const money = n => '$' + n.toLocaleString('en-US');
const dur = m => { const d = Math.floor(m / 1440), h = Math.floor(m % 1440 / 60), n = m % 60; return [d && d + 'd', h && h + 'h', n && n + 'm'].filter(Boolean).join(' ') || '0h'; };
const day = t => new Date(t * 60000).toLocaleDateString('en-GB', { day: 'numeric', month: 'short', timeZone: 'UTC' });
const hm = t => new Date(t * 60000).toISOString().slice(11, 16);
const when = t => day(t) + ', ' + hm(t);
const iso = t => new Date(t * 60000).toISOString().slice(0, 10), mins = s => Date.parse(s + 'T00:00Z') / 60000;
const FIRST = '2024-12-01';

/* Saved in this browser only, so a visit picks up where the last one ended */
const DEF = {
  plan: { from: 'Jeddah', to: 'PortLouis', date: FIRST, sort: 'cost', direct: false }, build: { stops: ['Jeddah', 'Sydney', 'Lisbon', 'Dubai'], date: FIRST },
  filters: { carriers: [], avoid: [], regions: [], layover: 0, max: 24 }, net: { carrier: '', cost: 50000, calm: false }, bookings: [], name: '', dockPort: 'Karachi',
  docks: { Karachi: { slots: 2, berths: [{ id: 1, name: 'Sea Lantern', arrive: '12 Dec, 05:30', hours: 6 }], waiting: [{ id: 2, name: 'Coral Wind', arrive: '12 Dec, 07:00', hours: 8 }, { id: 3, name: 'Northern Gull', arrive: '12 Dec, 09:15', hours: 4 }, { id: 4, name: 'Amber Tide', arrive: '12 Dec, 11:40', hours: 5 }] } },
  audio: { muted: false, music: .55, sea: .5, fx: .6 }
};
let S = structuredClone(DEF);
try { const o = JSON.parse(localStorage.getItem('graph-navigator') || '{}'); for (const k in DEF) if (k in o) S[k] = DEF[k] && typeof DEF[k] === 'object' && !Array.isArray(DEF[k]) && k !== 'docks' ? { ...DEF[k], ...o[k] } : o[k]; } catch {}
const save = () => { try { localStorage.setItem('graph-navigator', JSON.stringify(S)); } catch {} };
let picked = null, booking = null, view = '';

const F = () => ({ carriers: S.filters.carriers, avoid: S.filters.avoid, storm: S.filters.regions.flatMap(r => REGIONS[r]), layover: S.filters.layover * 60, maxVoyage: S.filters.max < 24 ? S.filters.max * 60 : 0 });
const filtering = () => { const f = S.filters; return f.carriers.length || f.avoid.length || f.regions.length || f.layover || f.max < 24; };

let tt; function toast(msg, act, fn) {
  const t = id('toast'); t.innerHTML = `<span>${esc(msg)}</span>${act ? `<button class="link">${act}</button>` : ''}`; t.classList.add('on');
  if (act) t.querySelector('button').onclick = () => { fn(); t.classList.remove('on'); }; clearTimeout(tt); tt = setTimeout(() => t.classList.remove('on'), act ? 7000 : 3500);
}
const opts = (list, sel) => list.map(p => `<option value="${p}"${p === sel ? ' selected' : ''}>${P(p)}</option>`).join('');
const groups = sel => Object.entries(REGIONS).map(([r, l]) => `<optgroup label="${r}">${opts(l, sel)}</optgroup>`).join('');
const legLine = v => `${when(v.depart)}: ${P(v.from)} to ${P(v.to)} with ${C(v.carrier)}`;
const legTip = v => `<b>${P(v.from)} to ${P(v.to)}</b>${C(v.carrier)}, ${money(v.cost)}<br>Departs ${when(v.depart)}<br>Arrives ${when(v.arrive)}`;
const legList = legs => `<ol class="legs">${legs.map((v, i) => `<li><b>${P(v.from)} to ${P(v.to)}</b>${when(v.depart)} to ${when(v.arrive)}<br>${C(v.carrier)}, ${money(v.cost)}${legs[i + 1] ? `<br><span class="wait">Then ${dur(legs[i + 1].depart - v.arrive)} in ${P(v.to)}</span>` : ''}</li>`).join('')}</ol>`;
const markLeg = (root, i) => root.querySelectorAll('.legs li').forEach((l, k) => l.classList.toggle('now', k === i));

/* ---------- Plan ---------- */
function plan() {
  const s = S.plan, f = F(), after = mins(s.date);
  const can = G.reachable(s.from, after, f), yes = PORTS.filter(p => can.has(p)), no = PORTS.filter(p => p !== s.from && !can.has(p));
  id('p-from').innerHTML = groups(s.from);
  id('p-to').innerHTML = (yes.length ? `<optgroup label="Reachable from ${P(s.from)}">${opts(yes, s.to)}</optgroup>` : '') + `<optgroup label="No route from ${P(s.from)}">${opts(no, s.to)}</optgroup>`;
  id('p-date').value = s.date; id('p-direct').checked = s.direct;
  id('p-filters').innerHTML = filtering() ? 'Your preferences are applied. <a class="link" href="#filters">Change them</a>' : '';
  id('p-sort').innerHTML = [['cost', 'Cheapest'], ['minutes', 'Fastest'], ['stops', 'Fewest stops']].map(([k, n]) => `<button type="button" data-k="${k}" aria-pressed="${s.sort === k}">${n}</button>`).join('');
  const all = G.routes(s.from, s.to, after, f), fast = Graph.fastest(all), cheap = Graph.cheapest(all);
  const val = r => s.sort === 'stops' ? r.legs.length * 1e7 + r.cost : r[s.sort];
  const list = all.filter(r => !s.direct || r.legs.length === 1).sort((a, b) => val(a) - val(b) || a.cost - b.cost);
  id('p-count').textContent = list.length ? `${list.length} ${list.length === 1 ? 'route' : 'routes'} to ${P(s.to)}` : `No ${s.direct && all.length ? 'direct ' : ''}route to ${P(s.to)}`;
  if (!list.length) return none(s, after, f, all, yes);
  if (!list.some(r => r.key === picked)) picked = list[0].key;
  id('p-list').innerHTML = list.map((r, i) => {
    const on = r.key === picked, n = r.legs.length - 1;
    return `<div class="route" style="animation-delay:${Math.min(i, 8) * 60}ms"><button type="button" data-r="${r.key}" aria-expanded="${on}"><strong>${money(r.cost)}</strong><span class="d">${dur(r.minutes)}</span><small>${n ? `${n} ${n === 1 ? 'stop' : 'stops'}: ${r.legs.slice(0, -1).map(l => P(l.to)).join(', ')}` : 'Direct'}<br>Leaves ${when(r.depart)}</small><span class="tags">${r === cheap ? '<span class="tag">Cheapest</span>' : ''}${r === fast ? '<span class="tag t">Fastest</span>' : ''}</span></button>${on ? legList(r.legs) + '<button type="button" class="btn" data-book>Book this route</button>' : ''}</div>`;
  }).join('');
  const r = list.find(r => r.key === picked);
  Chart.route({ legs: r.legs, others: list.filter(x => x !== r).flatMap(x => x.legs.map(l => [l.from, l.to])), tips: r.legs.map(legTip), lines: r.legs.map(legLine), onLeg: i => markLeg(id('p-list'), i) });
}
function none(s, after, f, all, yes) {
  const bits = [], early = G.routes(s.from, s.to, 0, f), free = filtering() ? G.routes(s.from, s.to, after) : [];
  if (s.from === s.to) bits.push('<p>Both ports are the same. Pick a different destination.</p>');
  else {
    if (s.direct && all.length) bits.push(`<p>${all.length} ${all.length === 1 ? 'route' : 'routes'} with stops can take you there.</p><button class="btn" data-a="stops">Show routes with stops</button>`);
    else if (free.length) bits.push(`<p>Your preferences rule out ${free.length} ${free.length === 1 ? 'route' : 'routes'}.</p><button class="btn" data-a="clear">Clear preferences</button>`);
    else if (early.length) { const t = Math.max(...early.map(r => r.depart)); bits.push(`<p>The last one leaves ${P(s.from)} on ${day(t)}.</p><button class="btn" data-a="date" data-v="${iso(t)}">Search from ${day(t)}</button>`); }
    else bits.push(`<p>No set of ships connects ${P(s.from)} and ${P(s.to)} in time, on any date in the timetable.</p>`);
    if (yes.length) bits.push(`<p><b>From ${P(s.from)} you can reach</b></p><div class="chips" style="margin:0">${yes.slice(0, 10).map(p => `<button class="chip" data-a="to" data-v="${p}">${P(p)}</button>`).join('')}</div>`);
    else bits.push(`<p>No ship leaves ${P(s.from)} on or after ${day(after)}.</p>`);
  }
  id('p-list').innerHTML = `<div class="empty">${bits.join('')}</div>`;
  Chart.blank(s.from === s.to ? [s.from] : [s.from, s.to], '');
}
const setPlan = o => { Object.assign(S.plan, o); save(); plan(); };
id('p-from').onchange = e => setPlan({ from: e.target.value }); id('p-to').onchange = e => setPlan({ to: e.target.value });
id('p-date').onchange = e => setPlan({ date: e.target.value || FIRST }); id('p-direct').onchange = e => setPlan({ direct: e.target.checked });
id('p-swap').onclick = () => setPlan({ from: S.plan.to, to: S.plan.from }); id('planform').onsubmit = e => e.preventDefault();
id('p-sort').onclick = e => { const b = e.target.closest('button'); if (b) { picked = null; const k = b.dataset.k; setPlan({ sort: k }); $(`#p-sort [data-k=${k}]`).focus(); } };
id('p-list').onclick = e => {
  const r = e.target.closest('[data-r]'), a = e.target.closest('[data-a]');
  if (r) { picked = r.dataset.r; Sound.play('pick'); plan(); $(`[data-r="${picked}"]`).focus({ preventScroll: true }); }
  else if (e.target.closest('[data-book]')) { startBooking(picked.split('-').map(n => G.voyages[n])); }
  else if (a) { const v = a.dataset.v, k = a.dataset.a; if (k === 'clear') { S.filters = structuredClone(DEF.filters); nav(); } setPlan(k === 'stops' ? { direct: false } : k === 'to' ? { to: v } : k === 'date' ? { date: v } : {}); }
};
Chart.onPort = (p, e) => {
  const out = [...G.ports.get(p)].length;
  if (view === 'network') return void Chart.showTip(`<b>${P(p)}</b>${out} ${out === 1 ? 'voyage leaves' : 'voyages leave'} here in December`, e, 1);
  const t = Chart.showTip(`<b>${P(p)}</b>${out} ${out === 1 ? 'voyage' : 'voyages'} in December<br>` + (view === 'plan' ? '<button class="btn" data-k="from">Sail from here</button><button class="btn" data-k="to">Sail to here</button>' : '<button class="btn" data-k="add">Add to route</button>'), e, 1);
  t.onclick = x => { const b = x.target.closest('button'); if (!b) return; const k = b.dataset.k; Sound.play('pick'); Chart.hideTip(); k === 'add' ? setStops([...S.build.stops, p]) : setPlan({ [k]: p }); };
};

/* ---------- Build ---------- */
function build() {
  const s = S.build, f = F(), st = s.stops; id('b-date').value = s.date;
  const { ok, legs } = G.multiLeg(st, mins(s.date), f); let ready = mins(s.date);
  id('b-stops').innerHTML = st.map((p, i) => {
    const l = legs[i], label = i === 0 ? 'Start' : i === st.length - 1 ? 'End' : 'Stop ' + i; let leg = '';
    if (i < st.length - 1) {
      const way = l ? null : helps(st, i, bridge(p, st[i + 1], ready, f), f);
      leg = `<div class="leg${l ? '' : ' no'}"><div>${l ? `${C(l.carrier)}, ${money(l.cost)}<br>${when(l.depart)} to ${when(l.arrive)}` : `<b>${p === st[i + 1] ? 'Same port twice' : 'No ship makes this leg in time'}</b>${way ? `<br><button type="button" class="link" data-fix="${i}" data-w="${way.join()}">Go via ${way.map(P).join(', ')}</button>` : ''}`}</div><button type="button" class="icon" data-ins="${i + 1}" aria-label="Insert a stop after ${P(p)}">${ico('plus')}</button></div>`;
      if (l) ready = l.arrive + f.layover;
    }
    return `<li><div class="stop"><select id="stop${i}" data-i="${i}" aria-label="${label}">${groups(p)}</select><button type="button" class="icon" data-up="${i}" aria-label="Move ${P(p)} earlier"${i ? '' : ' disabled'}>${ico('up')}</button><button type="button" class="icon" data-dn="${i}" aria-label="Move ${P(p)} later"${i < st.length - 1 ? '' : ' disabled'}>${ico('down')}</button><button type="button" class="icon" data-rm="${i}" aria-label="Remove ${P(p)}"${st.length > 2 ? '' : ' disabled'}>${ico('x')}</button></div>${leg}</li>`;
  }).join('');
  const it = ok && Graph.itinerary(legs), order = ok ? null : reorder(st, f), bad = legs.filter(l => !l).length;
  id('b-sum').innerHTML = `<button type="button" class="btn ghost" data-ins="${st.length}">${ico('plus')}Add a stop at the end</button>` + (ok ? `<div><strong>${money(it.cost)}</strong><br>${dur(it.minutes)} from ${day(it.depart)} to ${day(it.arrive)}. The cheapest ships that connect.</div><button type="button" class="btn" data-book>Book this route</button>` : `<p><b>${bad} ${bad === 1 ? 'leg needs' : 'legs need'} fixing</b><br>Change a stop, the order, or leave earlier.</p>${order ? `<button type="button" class="btn" data-order="${order.join()}">Use an order that works</button><p>${order.map(P).join(', ')}</p>` : ''}`);
  const show = legs.map((l, i) => l || { from: st[i], to: st[i + 1], bad: 1 }).filter(l => l.from !== l.to);
  if (show.length) Chart.route({ legs: show, tips: show.map(l => l.bad ? `<b>${P(l.from)} to ${P(l.to)}</b>No ship in time` : legTip(l)), lines: show.map(l => l.bad || !ok ? 'Purple dashes mark a leg with no ship' : legLine(l)) });
  else Chart.blank([st[0]], '');
}
function bridge(a, b, after, f) { const r = Graph.cheapest(G.routes(a, b, after, f)); return r && r.legs.length > 1 ? r.legs.slice(0, -1).map(l => l.to) : null; }
const gaps = (st, f) => G.multiLeg(st, mins(S.build.date), f).legs.filter(l => !l).length;
// Only suggest a detour that leaves fewer broken legs than before
const helps = (st, i, way, f) => way && !way.some(p => st.includes(p)) && gaps([...st.slice(0, i + 1), ...way, ...st.slice(i + 1)], f) < gaps(st, f) ? way : null;
function reorder(st, f) {                                  // cheapest order of the same stops that ships can really sail
  if (st.length > 7 || new Set(st).size < st.length) return null; let best = null;
  (function go(done, left) {
    if (done.length > 1 && !G.multiLeg(done, mins(S.build.date), f).ok) return;
    if (!left.length) { const c = G.multiLeg(done, mins(S.build.date), f).legs.reduce((s, l) => s + l.cost, 0); if (!best || c < best.c) best = { c, a: done }; return; }
    left.forEach((p, i) => go([...done, p], left.filter((_, k) => k !== i)));
  })([], st); return best && best.a;
}
const setStops = a => { S.build.stops = a; save(); build(); };
id('b-date').onchange = e => { S.build.date = e.target.value || FIRST; save(); build(); };
id('b-stops').onchange = e => { const i = +e.target.dataset.i, a = [...S.build.stops]; a[i] = e.target.value; setStops(a); id('stop' + i).focus(); };
id('build').addEventListener('click', e => {
  const b = e.target.closest('button'); if (!b) return; const a = [...S.build.stops], d = b.dataset;
  if ('ins' in d) {                                       // suggest a port that really continues the journey
    const i = +d.ins, { legs } = G.multiLeg(a.slice(0, i), mins(S.build.date), F()), prev = legs.filter(Boolean).pop(), ready = prev ? prev.arrive + F().layover : mins(S.build.date);
    const next = [...G.ports.get(a[i - 1])].filter(v => v.depart >= ready && G.allowed(v, F()) && !a.includes(v.to)).sort((x, y) => x.cost - y.cost)[0];
    a.splice(i, 0, next ? next.to : PORTS.find(p => !a.includes(p))); setStops(a); id('stop' + i).focus();
  } else if ('fix' in d) { a.splice(+d.fix + 1, 0, ...d.w.split(',')); setStops(a); Sound.play('bell'); }
  else if ('order' in d) { setStops(d.order.split(',')); Sound.play('bell'); }
  else if ('up' in d || 'dn' in d) { const i = +(d.up ?? d.dn), j = 'up' in d ? i - 1 : i + 1; [a[i], a[j]] = [a[j], a[i]]; setStops(a); id('stop' + j).focus(); }
  else if ('rm' in d) { const old = [...a], [gone] = a.splice(+d.rm, 1); setStops(a); toast(P(gone) + ' removed', 'Undo', () => setStops(old)); }
  else if ('book' in d) startBooking(G.multiLeg(a, mins(S.build.date), F()).legs);
});

/* ---------- Bookings ---------- */
function startBooking(legs) { booking = { legs, pax: 1 }; location.hash = 'bookings'; if (view === 'bookings') bookings(); }
function bookings(fresh) {
  const k = id('k-form');
  if (booking) {
    const it = Graph.itinerary(booking.legs), a = it.legs[0].from, b = it.legs[it.legs.length - 1].to;
    k.innerHTML = `<div class="paper book"><div><h2>${P(a)} to ${P(b)}</h2>${legList(it.legs)}</div><form><label for="k-name">Passenger name<input id="k-name" required maxlength="60" autocomplete="name" value="${esc(S.name)}"></label><div><label for="k-pax">Passengers</label><div class="pax"><button type="button" class="icon" data-n="-1" aria-label="One fewer">${ico('minus')}</button><input id="k-pax" type="number" min="1" max="100" required value="${booking.pax}"><button type="button" class="icon" data-n="1" aria-label="One more">${ico('plus')}</button></div></div><div class="total"><span id="k-each"></span><strong id="k-total"></strong></div><button class="btn">Confirm booking</button><button type="button" class="link" data-x>Cancel</button></form></div>`;
    const px = id('k-pax'), sum = () => { booking.pax = Math.max(1, Math.min(100, +px.value || 1)); id('k-total').textContent = money(it.cost * booking.pax); id('k-each').textContent = money(it.cost) + ' each'; }; sum(); px.oninput = sum;
    k.querySelector('form').onclick = e => { const n = e.target.closest('[data-n]'); if (n) { px.value = Math.max(1, Math.min(100, booking.pax + +n.dataset.n)); sum(); } else if (e.target.closest('[data-x]')) { booking = null; bookings(); } };
    k.querySelector('form').onsubmit = e => {
      e.preventDefault(); const name = id('k-name').value.trim(); if (!name) { id('k-name').value = ''; return id('k-name').reportValidity(); }
      let ref; do ref = 'BK' + (1000 + Math.random() * 9000 | 0); while (S.bookings.some(b => b.ref === ref));
      S.name = name; S.bookings.unshift({ ref, name, pax: booking.pax, legs: booking.legs.map(v => v.id) }); booking = null; save(); Sound.play('horn'); setTimeout(() => Sound.play('bell'), 1300); bookings(ref); $('.ticket').scrollIntoView({ block: 'center', behavior: 'smooth' });
    };
  } else k.innerHTML = S.bookings.length ? '' : `<div class="paper empty" style="max-width:520px;padding:24px"><h2>No tickets yet</h2><p>Find a voyage you like, then choose Book this route. Your tickets are kept here, in this browser.</p><a class="btn" href="#plan">Plan a voyage</a></div>`;
  id('k-list').innerHTML = S.bookings.length ? `<h2>Your tickets</h2>` + S.bookings.map(b => { const it = Graph.itinerary(b.legs.map(n => G.voyages[n])); return `<article class="ticket${b.ref === fresh ? ' new' : ''}"><img src="art/market.webp" alt=""><div class="mid"><h2>${P(it.legs[0].from)} to ${P(it.legs[it.legs.length - 1].to)}</h2>${legList(it.legs)}</div><div class="stub"><span class="stamp">Confirmed</span><b>${esc(b.name)}</b><span>${b.pax} ${b.pax === 1 ? 'passenger' : 'passengers'}</span><strong>${money(it.cost * b.pax)}</strong><span>Reference ${b.ref}</span><button class="link" data-c="${b.ref}">Cancel ticket</button></div></article>`; }).join('') : '';
}
id('k-list').onclick = e => { const b = e.target.closest('[data-c]'); if (!b) return; const old = [...S.bookings]; S.bookings = old.filter(x => x.ref !== b.dataset.c); save(); bookings(); toast('Ticket cancelled', 'Undo', () => { S.bookings = old; save(); bookings(); }); };

/* ---------- Docks ---------- */
let dock; const keep = () => { S.docks[S.dockPort] = dock.toJSON(); save(); };
const ship = '<svg aria-hidden="true"><use href="#ship"/></svg>';
function docks(fresh = []) {
  dock = new Dock(S.docks[S.dockPort]); id('d-port').innerHTML = groups(S.dockPort); id('d-slots').textContent = dock.slots;
  id('d-less').disabled = dock.slots <= 1; id('d-more').disabled = dock.slots >= 6;
  const q = dock.queue.toArray(), w = dock.waits(), free = dock.slots - dock.berths.length;
  id('d-fill').disabled = !q.length || free < 1; id('d-fill').textContent = !q.length ? 'No ships waiting' : free < 1 ? 'All berths are full' : 'Dock waiting ships';
  id('d-berths').innerHTML = dock.berths.map(s => `<li class="berth${fresh.includes(s.id) ? ' new' : ''}"><div class="in">${ship}<p><b>${esc(s.name)}</b>${s.hours}h to unload</p></div><button type="button" data-id="${s.id}">Send off<span class="sr"> ${esc(s.name)}</span></button></li>`).join('') + '<li class="berth free"><p>Free berth</p></li>'.repeat(Math.max(0, free));
  id('d-qh').textContent = q.length ? `${q.length} waiting offshore` : 'Nobody waiting';
  id('d-queue').innerHTML = q.map((s, i) => `<li class="qs">${ship}<div><b>${esc(s.name)}</b><br><small>Arrived ${esc(s.arrive)}. ${w[i] ? `Berth in about ${w[i]}h` : 'Can dock now'}</small></div></li>`).join('') || `<li>Ships you add wait here and dock in the order they arrive.</li>`;
}
id('d-port').onchange = e => { S.dockPort = e.target.value; save(); docks(); };
id('d-fill').onclick = () => { const d = dock.fill(); keep(); docks(d.map(s => s.id)); Sound.play('horn'); };
for (const [b, n] of [['d-less', -1], ['d-more', 1]]) id(b).onclick = () => { if (n < 0 && dock.berths.length >= dock.slots) return toast('Send a ship off first'); dock.slots += n; keep(); docks(); };
id('d-berths').onclick = e => { const b = e.target.closest('[data-id]'); if (!b) return; const n = +b.dataset.id; b.disabled = true; b.closest('.berth').classList.add('go'); Sound.play('turn'); const d = dock, port = S.dockPort; setTimeout(() => { d.depart(n); S.docks[port] = d.toJSON(); save(); if (view === 'docks' && S.dockPort === port) docks(); }, matchMedia('(prefers-reduced-motion:reduce)').matches ? 0 : 1200); };
id('d-form').onsubmit = e => {
  e.preventDefault(); const name = id('s-name').value.trim(); if (!name) return;
  dock.arrive({ id: Date.now(), name, arrive: when(Date.parse(id('s-date').value + 'T' + id('s-time').value + 'Z') / 60000), hours: +id('s-hours').value }); keep(); docks(); id('s-name').value = ''; id('s-name').focus(); Sound.play('bell'); toast(name + ' joined the queue');
};

/* ---------- Network ---------- */
function network() {
  const s = S.net, storm = F().storm; if (!storm.length) s.calm = false;
  id('n-carrier').innerHTML = `<option value="">All companies</option>` + CARRIERS.map(c => `<option value="${c}"${c === s.carrier ? ' selected' : ''}>${C(c)}</option>`).join('');
  id('n-cost').value = s.cost; id('n-cval').textContent = money(s.cost); id('n-calm').checked = s.calm; id('n-calm').disabled = !storm.length;
  id('n-note').innerHTML = storm.length ? '' : 'To use calm seas, first <a class="link" href="#filters">mark the stormy waters</a>.';
  const on = v => (!s.carrier || v.carrier === s.carrier) && v.cost <= s.cost && !(s.calm && (storm.includes(v.from) || storm.includes(v.to)));
  const live = G.voyages.filter(on), lanes = {}; for (const v of G.voyages) { const k = v.from + '|' + v.to; (lanes[k] ||= []).push(v); }
  Chart.network(Object.values(lanes).map(l => { const a = l.filter(on); return { from: l[0].from, to: l[0].to, on: a.length > 0, html: a.length ? `<b>${P(l[0].from)} to ${P(l[0].to)}</b>` + a.map(v => `<p>${C(v.carrier)}, ${money(v.cost)}<br>${when(v.depart)}</p>`).join('') : '' }; }));
  const n = {}; live.forEach(v => { n[v.from] = (n[v.from] || 0) + 1; n[v.to] = (n[v.to] || 0) + 1; }); const top = Object.entries(n).sort((a, b) => b[1] - a[1]).slice(0, 7), min = live.reduce((a, b) => !a || b.cost < a.cost ? b : a, null);
  id('n-side').innerHTML = `<div><div class="big">${live.length} of ${G.voyages.length}</div>voyages match, linking ${Object.keys(n).length} of ${PORTS.length} ports</div>` + (min ? `<div><b>Cheapest voyage</b><br>${P(min.from)} to ${P(min.to)}, ${money(min.cost)} with ${C(min.carrier)}</div><h2>Busiest ports</h2><div class="bars">${top.map(([p, c]) => `<div>${P(p)}<i style="width:${c / top[0][1] * 100}%"></i>${c}</div>`).join('')}</div>` : '<p>Raise the price or choose another company.</p>') + `<button type="button" class="btn ghost" id="n-reset">Show everything</button>`;
  id('n-reset').onclick = () => { S.net = { ...DEF.net }; save(); network(); };
}
id('n-carrier').onchange = e => { S.net.carrier = e.target.value; save(); network(); }; id('n-calm').onchange = e => { S.net.calm = e.target.checked; save(); network(); };
id('n-cost').oninput = e => { id('n-cval').textContent = money(+e.target.value); }; id('n-cost').onchange = e => { S.net.cost = +e.target.value; save(); network(); };

/* ---------- Preferences ---------- */
function filters() {
  const f = S.filters, k = F(), n = G.voyages.filter(v => G.allowed(v, k)).length;
  id('f-sum').textContent = filtering() ? `${n} of ${G.voyages.length} voyages fit. Every search uses these.` : `All ${G.voyages.length} voyages are open to you.`;
  id('f-carriers').innerHTML = CARRIERS.map(c => `<button type="button" class="chip" data-v="${c}" aria-pressed="${f.carriers.includes(c)}">${C(c)} <small>${G.voyages.filter(v => v.carrier === c).length} voyages</small></button>`).join('');
  id('f-storm').innerHTML = Object.keys(REGIONS).map(r => `<button type="button" class="chip" data-v="${r}" aria-pressed="${f.regions.includes(r)}">${r}</button>`).join('');
  id('f-add').innerHTML = '<option value="">Choose a port</option>' + opts(PORTS.filter(p => !f.avoid.includes(p)));
  id('f-avoid').innerHTML = f.avoid.map(p => `<button type="button" class="chip" data-v="${p}" aria-label="Stop avoiding ${P(p)}">${P(p)}${ico('x')}</button>`).join('');
  id('f-lay').value = f.layover; id('f-max').value = f.max; id('f-layv').textContent = f.layover ? f.layover + 'h' : 'none'; id('f-maxv').textContent = f.max < 24 ? f.max + 'h' : 'any'; nav();
}
const flip = (a, v) => a.includes(v) ? a.filter(x => x !== v) : [...a, v];
for (const [el, key] of [['f-carriers', 'carriers'], ['f-storm', 'regions'], ['f-avoid', 'avoid']]) id(el).onclick = e => { const b = e.target.closest('[data-v]'); if (!b) return; S.filters[key] = flip(S.filters[key], b.dataset.v); save(); filters(); const x = [...id(el).children].find(c => c.dataset.v === b.dataset.v); (x || id('f-add')).focus(); };
id('f-add').onchange = e => { if (e.target.value) { S.filters.avoid.push(e.target.value); save(); filters(); } };
id('f-lay').oninput = e => { S.filters.layover = +e.target.value; save(); filters(); }; id('f-max').oninput = e => { S.filters.max = +e.target.value; save(); filters(); };
id('f-reset').onclick = () => { const old = S.filters; S.filters = structuredClone(DEF.filters); save(); filters(); toast('Preferences cleared', 'Undo', () => { S.filters = old; save(); filters(); }); };

/* ---------- Moving between views ---------- */
const VIEWS = { plan: ['Plan', plan], build: ['Build', build], bookings: ['Bookings', bookings], docks: ['Docks', docks], network: ['Network', network], filters: ['Filters', filters] };
id('cards').innerHTML = [['plan', 'charttable', 'Plan a voyage', 'Compare the fastest, cheapest and direct routes.'], ['build', 'galleon', 'Build a route', 'Choose every stop and we find the ships.'], ['bookings', 'market', 'Bookings', 'Your tickets, ready at the pier.'], ['docks', 'quay', 'Harbour docks', 'Bring waiting ships in, first come, first served.'], ['network', 'oldmap', 'The network', 'See all 150 voyages at once, then filter them.'], ['filters', 'cabin', 'Preferences', 'Companies, storms, ports to avoid and layovers.']].map(([h, a, t, p]) => `<a href="#${h}"><span><img src="art/${a}.webp" alt="" loading="lazy"></span><div><h2>${t}</h2><p>${p}</p></div></a>`).join('');
function nav() { $('nav').innerHTML = Object.entries(VIEWS).map(([k, [n]]) => `<a href="#${k}"${k === view ? ' aria-current="page"' : ''}>${ico(k)}${n}${k === 'filters' && filtering() ? '<i></i><span class="sr">, active</span>' : ''}</a>`).join(''); }
function open(first) {
  const h = location.hash.slice(1), v = VIEWS[h] ? h : 'home'; if (h === 'main' || v === view) return;
  view = v; document.body.dataset.view = v; nav(); Scenes.show(v);
  document.querySelectorAll('.view').forEach(s => { s.hidden = s.id !== v; });
  const slot = $(`#${v} .mapslot`); if (slot) Chart.mount(slot); if (VIEWS[v]) VIEWS[v][1]();
  if (first !== true) { scrollTo(0, 0); id('main').focus({ preventScroll: true }); if (!rolling) Sound.play('turn'); }
}
let rolling = false; const wave = 'M0 60Q100 0 200 60T400 60T600 60T800 60T1000 60V1000H0z';
id('wipe').innerHTML = ['#8ccbc4', '#2f8a8f', '#0d3b43'].map((c, i) => `<svg viewBox="0 0 1000 1000" preserveAspectRatio="none"><path d="${wave}" fill="${c}" transform="translate(0 ${i * 46})"/><path d="M0 60Q100 0 200 60T400 60T600 60T800 60T1000 60" fill="none" stroke="#fff" stroke-width="7" opacity=".7" transform="translate(0 ${i * 46})"/></svg>`).join('');
id('setsail').onclick = e => {
  if (matchMedia('(prefers-reduced-motion:reduce)').matches) return; e.preventDefault(); if (rolling) return; rolling = true;
  setTimeout(() => Sound.play('wave'), 60); id('wipe').classList.add('go'); setTimeout(() => { location.hash = 'plan'; }, 960); setTimeout(() => { id('wipe').classList.remove('go'); rolling = false; }, 2200);
};
addEventListener('hashchange', open);

/* ---------- Sound ---------- */
const showSound = () => { const b = id('sound'); b.setAttribute('aria-pressed', Sound.on); b.innerHTML = `${ico(Sound.on ? 'sound' : 'mute')}<span>${Sound.on ? 'Sound on' : 'Sound off'}</span>`; b.setAttribute('aria-label', 'Music and sea sounds'); };
for (const k of ['music', 'sea', 'fx']) { Sound.set(k, S.audio[k]); const r = id('v-' + k); r.value = S.audio[k]; r.oninput = () => { S.audio[k] = +r.value; Sound.set(k, +r.value); save(); }; r.onchange = () => { if (k === 'fx') Sound.play('pick'); }; }
id('sound').onclick = () => { Sound.toggle(); S.audio.muted = !Sound.on; save(); showSound(); };
id('mix').onclick = () => { const m = id('mixer'); m.hidden = !m.hidden; id('mix').setAttribute('aria-expanded', !m.hidden); };
// Browsers only allow sound after a click, so the first one anywhere starts it, unless it was switched off before.
document.addEventListener('click', e => {
  if (!S.audio.muted && !Sound.on && !e.target.closest('.snd')) { Sound.toggle(true); showSound(); }
  if (!e.target.closest('.snd') && !id('mixer').hidden) { id('mixer').hidden = true; id('mix').setAttribute('aria-expanded', false); }
  if (e.target.closest('button,a,select,.chk')) Sound.play('tap');
}, true);
addEventListener('keydown', e => { if (e.key === 'Escape') { Chart.hideTip(); if (!id('mixer').hidden) { id('mixer').hidden = true; id('mix').focus(); } } });
showSound(); open(true); document.fonts?.ready.then(() => Chart.el.parentNode && Chart.mount(Chart.el.parentNode));
}
