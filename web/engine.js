/* Route engine: a web port of the Graph in main.cpp.
   Ports are vertices, voyages are directed edges, stored as an adjacency list
   built on the same hand-written linked list and queue as DataStructures.h. */

class LinkedList {
  constructor() { this.head = this.tail = null; this.size = 0; }
  push(data) {
    const n = { data, next: null };
    if (!this.head) this.head = this.tail = n; else { this.tail.next = n; this.tail = n; }
    this.size++;
  }
  *[Symbol.iterator]() { for (let n = this.head; n; n = n.next) yield n.data; }
}

class Queue {
  constructor(items = []) { this.list = new LinkedList(); items.forEach(i => this.list.push(i)); }
  get size() { return this.list.size; }
  enqueue(x) { this.list.push(x); }
  dequeue() {
    const n = this.list.head;
    if (!n) return null;
    this.list.head = n.next;
    if (!n.next) this.list.tail = null;
    this.list.size--;
    return n.data;
  }
  toArray() { return [...this.list]; }
}

// Minutes since 1970. "26/12/2024", "20:30"
function toMinutes(date, time) {
  const [d, m, y] = date.split('/').map(Number), [h, n] = time.split(':').map(Number);
  return Date.UTC(y, m - 1, d, h, n) / 60000;
}

const NO_FILTERS = { carriers: [], avoid: [], storm: [], layover: 0, maxVoyage: 0 };

class Graph {
  constructor(text) {
    this.ports = new Map();       // name -> LinkedList of voyages leaving that port
    this.voyages = [];
    for (const line of text.trim().split('\n')) {
      const [from, to, date, dep, arr, cost, carrier] = line.trim().split(/\s+/);
      const depart = toMinutes(date, dep);
      let arrive = toMinutes(date, arr);
      if (arrive < depart) arrive += 1440;          // overnight ship lands the next day
      const v = { id: this.voyages.length, from, to, depart, arrive, cost: +cost, carrier };
      this.voyages.push(v);
      for (const p of [from, to]) if (!this.ports.has(p)) this.ports.set(p, new LinkedList());
      this.ports.get(from).push(v);
    }
  }

  allowed(v, f = NO_FILTERS) {
    if (f.carriers.length && !f.carriers.includes(v.carrier)) return false;
    if (f.avoid.includes(v.from) || f.avoid.includes(v.to)) return false;
    if (f.storm.includes(v.from) || f.storm.includes(v.to)) return false;
    return !(f.maxVoyage && v.arrive - v.depart > f.maxVoyage);
  }

  // Depth-first search with backtracking. Calls found(path) for every valid itinerary.
  search(from, to, after, f, found) {
    const visited = new Set(), path = [];
    const visit = (port, ready) => {
      visited.add(port);
      for (const v of this.ports.get(port)) {
        if (v.depart < ready || visited.has(v.to) || !this.allowed(v, f)) continue;
        path.push(v);
        if (to === null || v.to === to) found(path);
        if (v.to !== to) visit(v.to, v.arrive + f.layover);
        path.pop();
      }
      visited.delete(port);
    };
    if (this.ports.has(from) && from !== to) visit(from, after);
  }

  routes(from, to, after = 0, f = NO_FILTERS) {
    const out = [];
    this.search(from, to, after, f, p => out.push(Graph.itinerary(p)));
    return out;
  }

  reachable(from, after = 0, f = NO_FILTERS) {
    const s = new Set();
    this.search(from, null, after, f, p => s.add(p[p.length - 1].to));
    return s;
  }

  static itinerary(path) {
    const legs = [...path], first = legs[0], last = legs[legs.length - 1];
    return {
      key: legs.map(v => v.id).join('-'), legs,
      cost: legs.reduce((s, v) => s + v.cost, 0),
      minutes: last.arrive - first.depart, depart: first.depart, arrive: last.arrive
    };
  }

  static fastest(rs) { return rs.reduce((a, b) => !a || b.minutes < a.minutes || (b.minutes === a.minutes && b.cost < a.cost) ? b : a, null); }
  static cheapest(rs) { return rs.reduce((a, b) => !a || b.cost < a.cost ? b : a, null); }

  // The user picks the stops. Finds the cheapest set of ships that connect in date order.
  // If no full set exists, returns the legs that work and null for each one that does not.
  multiLeg(stops, after = 0, f = NO_FILTERS) {
    let best = null;
    const options = (i, ready) => [...this.ports.get(stops[i])].filter(v =>
      v.to === stops[i + 1] && v.depart >= ready && this.allowed(v, f));
    const go = (i, ready, path, cost) => {
      if (best && cost >= best.cost) return;
      if (i === stops.length - 1) { best = { cost, legs: [...path] }; return; }
      for (const v of options(i, ready)) go(i + 1, v.arrive + f.layover, [...path, v], cost + v.cost);
    };
    if (stops.length > 1) go(0, after, [], 0);
    if (best) return { ok: true, legs: best.legs };
    const legs = [];
    let ready = after;
    for (let i = 0; i < stops.length - 1; i++) {
      const v = options(i, ready).sort((a, b) => a.cost - b.cost)[0] || null;
      legs.push(v);
      if (v) ready = v.arrive + f.layover;
    }
    return { ok: false, legs };
  }
}

/* Docking: a port has a few berths; everyone else waits first come, first served. */
class Dock {
  constructor({ slots = 2, berths = [], waiting = [] } = {}) {
    this.slots = slots; this.berths = berths; this.queue = new Queue(waiting);
  }
  arrive(ship) { this.queue.enqueue(ship); }
  fill() {
    const docked = [];
    while (this.berths.length < this.slots && this.queue.size) {
      const s = this.queue.dequeue(); this.berths.push(s); docked.push(s);
    }
    return docked;
  }
  depart(id) { this.berths = this.berths.filter(s => s.id !== id); }
  // Hours until each waiting ship gets a berth, from the handling times ahead of it.
  waits() {
    const free = this.berths.map(s => s.hours);
    while (free.length < this.slots) free.push(0);
    return this.queue.toArray().map(s => {
      free.sort((a, b) => a - b);
      const w = free[0]; free[0] += s.hours; return w;
    });
  }
  toJSON() { return { slots: this.slots, berths: this.berths, waiting: this.queue.toArray() }; }
}

if (typeof module !== 'undefined') module.exports = { Graph, Dock, Queue, LinkedList, NO_FILTERS, toMinutes };
