import assert from "node:assert";
import test from "node:test";
import { read, step } from "../src/index.js";

const card = c => c.repeat(60);
const host = { who: "a".repeat(16), host: true, card: card("h") };
const friend = { who: "b".repeat(16), host: false, card: card("f") };

test("two players get each other's card", () => {
  const box = {};
  assert.deepEqual(step(box, host, 0).body, { place: 0, cards: [] });
  assert.deepEqual(step(box, friend, 1000).body, { place: 1, cards: [{ place: 0, card: card("h") }] });
  assert.deepEqual(step(box, host, 2000).body.cards, [{ place: 1, card: card("f") }]);
  assert.equal(step(box, { ...friend, card: card("g") }, 3000).body.place, 1);
  assert.equal(step(box, host, 4000).body.cards[0].card, card("g"));
});
test("no host, code in use, full, places of invitations", () => {
  assert.equal(step({}, friend, 0).status, 404);
  const box = {};
  step(box, host, 0);
  assert.equal(step(box, { ...host, who: "c".repeat(16) }, 1).status, 409);
  assert.equal(step(box, { ...friend, place: 3 }, 1).body.place, 3);
  assert.equal(step(box, { ...friend, who: "d".repeat(16), place: 3 }, 1).status, 409);
  assert.equal(step(box, { ...friend, who: "e".repeat(16) }, 1).body.place, 1);
  assert.equal(step(box, { ...friend, who: "f".repeat(16) }, 1).body.place, 2);
  assert.equal(step(box, { ...friend, who: "0".repeat(16) }, 1).status, 409);
});
test("forgets after 30 seconds, limits requests", () => {
  const box = {};
  step(box, host, 0);
  assert.equal(step(box, friend, 31_000).status, 404);
  let last;
  for (let i = 0; i < 160; i++) last = step(box, host, 40_000 + i);
  assert.equal(last.status, 429);
  assert.equal(step(box, host, 101_001).status, 200);
});
test("refuses what is not a request", () => {
  for (const bad of ["", "x", "null", "{}", JSON.stringify({ ...host, card: "short" }), JSON.stringify({ ...host, card: "<".repeat(60) }),
    JSON.stringify({ ...host, card: "a".repeat(1001) }), JSON.stringify({ ...friend, place: 0 }), JSON.stringify({ ...friend, who: "zz" })]) assert.equal(read(bad), null, bad);
  assert.ok(read(JSON.stringify(host)) && read(JSON.stringify({ ...friend, place: 2, extra: 1 })).extra === undefined);
});
