// The mailbox: two players who want to play together leave a card here, and each gets the other's.
//
// A card says how to reach a PC. It is encrypted with the room key, which never comes here, so this service can read
// neither names nor addresses in it. It needs both cards because a home router lets a friend in only after its own PC has
// sent something to that friend: the host has to learn the friend's address first.
//
//   POST /box/<32 hex digits>   {"who": "<16 hex digits>", "host": true|false, "place": 1..3 or absent, "card": "<text>"}
//   answers                     {"place": 0..3, "cards": [{"place": 0, "card": "..."}, ...]}      or {"error": "..."}
//
// Everybody in the room asks again every two or three seconds. Everything is kept in memory only and is gone 30 seconds after
// a player's last request.

const KEEP = 30_000;
const PLACES = 4;
const MOST_CARD = 1000;
const PER_MINUTE = 150;          // requests of one box: four players asking every two seconds

const errors = {
  none: "There is no room with this code. Is your friend still waiting in it?",
  used: "This code is already in use.",
  full: "The room is full.",
  busy: "Too many requests. Wait a minute.",
};

/** One request to one box. Pure, so that it can be tested without the service. */
export function step(box, ask, now) {
  box.people = (box.people || []).filter(p => now - p.at < KEEP);
  if (box.minute === undefined || now - box.minute > 60_000) { box.minute = now; box.count = 0; }
  if (++box.count > PER_MINUTE) return { status: 429, body: { error: errors.busy } };
  let me = box.people.find(p => p.who === ask.who);
  if (!me) {
    const taken = new Set(box.people.map(p => p.place));
    if (ask.host) {
      if (taken.has(0)) return { status: 409, body: { error: errors.used } };
      me = { who: ask.who, place: 0 };
    } else {
      if (!taken.has(0)) return { status: 404, body: { error: errors.none } };
      let place = ask.place;
      if (place === undefined) for (place = 1; taken.has(place); place++);
      if (place >= PLACES || taken.has(place)) return { status: 409, body: { error: errors.full } };
      me = { who: ask.who, place };
    }
    box.people.push(me);
  }
  me.at = now;
  me.card = ask.card;
  return { status: 200, body: { place: me.place, cards: box.people.filter(p => p !== me).map(p => ({ place: p.place, card: p.card })) } };
}

/** What a request may contain. Returns the clean request or null. */
export function read(text) {
  let m;
  try { m = JSON.parse(text); } catch { return null; }
  if (!m || typeof m !== "object" || !/^[0-9a-f]{16}$/.test(m.who) || typeof m.host !== "boolean") return null;
  if (typeof m.card !== "string" || !/^[A-Za-z0-9_-]{40,}$/.test(m.card) || m.card.length > MOST_CARD) return null;
  if (m.place !== undefined && ![1, 2, 3].includes(m.place)) return null;
  return { who: m.who, host: m.host, card: m.card, place: m.host ? undefined : m.place };
}

const json = (body, status = 200) => new Response(JSON.stringify(body), { status, headers: { "content-type": "application/json", "cache-control": "no-store" } });

export class Box {
  constructor() { this.box = {}; }
  async fetch(request) {
    const r = step(this.box, await request.json(), Date.now());
    return json(r.body, r.status);
  }
}

export default {
  async fetch(request, env) {
    const m = /^\/box\/([0-9a-f]{32})$/.exec(new URL(request.url).pathname);
    if (!m) return json({ error: "not found" }, 404);
    if (request.method !== "POST") return json({ error: "POST only" }, 405);
    if (Number(request.headers.get("content-length") || 0) > 2000) return json({ error: "too large" }, 413);
    const ask = read((await request.text()).slice(0, 2000));
    if (!ask) return json({ error: "bad request" }, 400);
    return env.BOX.get(env.BOX.idFromName(m[1])).fetch("https://box/", { method: "POST", body: JSON.stringify(ask) });
  },
};
