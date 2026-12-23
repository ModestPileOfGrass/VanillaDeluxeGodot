// The mailbox on this PC without any tool of the service: node test/local.mjs PORT. The same code answers.
import http from "node:http";
import worker, { Box } from "../src/index.js";

const boxes = new Map();
const env = { BOX: { idFromName: n => n, get: n => ({ fetch: (u, o) => boxes.get(n).fetch(new Request(u, o)) }) } };
const get = env.BOX.get;
env.BOX.get = n => { if (!boxes.has(n)) boxes.set(n, new Box()); return get(n); };

http.createServer(async (q, a) => {
  const body = [];
  for await (const c of q) body.push(c);
  const r = await worker.fetch(new Request("http://127.0.0.1" + q.url, { method: q.method, headers: q.headers, body: body.length ? Buffer.concat(body) : undefined }), env);
  a.writeHead(r.status, Object.fromEntries(r.headers)).end(Buffer.from(await r.arrayBuffer()));
}).listen(Number(process.argv[2] || 8787), "127.0.0.1", () => console.log("mailbox on this PC"));
