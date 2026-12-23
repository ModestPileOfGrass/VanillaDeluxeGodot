# Mailbox
A small web service (Cloudflare Worker) that lets two players find each other. Each leaves a card and gets the other's. The cards are encrypted with the room key, which never comes here: the service cannot read names or addresses in them. Cloudflare sees the IP address of every request, as with every website.

Test: `node --test`. Try it on this PC: `npx wrangler dev --local --ip 127.0.0.1`, then put `http://127.0.0.1:8787` into `mailbox` in `scripts/net/online.cfg`.

Only the owner deploys it: `npx wrangler deploy` with the owner's account. Then the address goes into `mailbox` in `scripts/net/online.cfg`. Without it, players send each other the invitation and, when needed, the answer as text.

Cost: one room that waits for five minutes makes about 150 requests per player. The free plan allows 100,000 per day.
