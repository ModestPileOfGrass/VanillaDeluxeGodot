#!/usr/bin/env python3
"""A made-up home network on this PC for net_test: a router with UPnP and two STUN servers. Nothing leaves the PC.

Usage: fake_home.py NET_TEST_PROGRAM
Runs the program's test "home" against several kinds of homes and checks its answers.
"""
import http.server
import socket
import struct
import subprocess
import sys
import threading
from pathlib import Path

LOG = []


class Router(http.server.BaseHTTPRequestHandler):
    kind = "open"

    def log_message(self, *a):
        pass

    def answer(self, code, text):
        b = text.encode()
        self.send_response(code)
        self.send_header("Content-Length", str(len(b)))
        self.end_headers()
        self.wfile.write(b)

    def do_GET(self):
        self.answer(200, "<root><service><serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>"
                         "<controlURL>/ctl</controlURL></service></root>" if self.path == "/desc.xml" else "")

    def do_POST(self):
        body = self.rfile.read(int(self.headers["Content-Length"])).decode()
        action = self.headers["SOAPAction"].split("#")[1].strip('"')
        LOG.append((action, body))
        if action == "AddPortMapping" and (self.kind == "refuses" or (self.kind == "forever" and "<NewLeaseDuration>0<" not in body)):
            return self.answer(500, "<errorCode>725</errorCode>")
        ip = "100.70.1.2" if self.kind == "double" else "203.0.113.9"
        self.answer(200, f"<NewExternalIPAddress>{ip}</NewExternalIPAddress>")


def ssdp(sock, http_port, kind):
    while True:
        try:
            data, who = sock.recvfrom(2000)
        except OSError:
            return
        if data.startswith(b"M-SEARCH") and kind != "none":
            sock.sendto(b"HTTP/1.1 200 OK\r\nLOCATION: http://10.99.99.99:80/evil.xml\r\n\r\n", who)     # another address: must be ignored
            sock.sendto(f"HTTP/1.1 200 OK\r\nLocation: http://127.0.0.1:{http_port}/desc.xml\r\n\r\n".encode(), who)


def stun(sock, port):
    while True:
        try:
            data, who = sock.recvfrom(2000)
        except OSError:
            return
        if port and len(data) == 20:
            ip = struct.unpack(">I", socket.inet_aton("203.0.113.9"))[0] ^ 0x2112a442
            sock.sendto(struct.pack(">HHI", 0x101, 12, 0x2112a442) + data[8:20] + struct.pack(">HHBBHI", 0x20, 8, 0, 1, port ^ 0x2112, ip), who)


def pcp(sock, kind):
    """PCP or NAT-PMP. In "second", the packets for 127.0.0.1 and those for the router behind it arrive here, too: the outside address
    of the first one is 127.0.0.77, so the second one is asked at 127.0.0.1 with the client 127.0.0.77 (PCP)."""
    while True:
        try:
            q, who = sock.recvfrom(2000)
        except OSError:
            return
        if kind == "pmp" and q[0] == 2:
            sock.sendto(b"\0\0\0\1" + bytes(4), who)
        elif kind == "pmp" and len(q) == 2:
            sock.sendto(b"\0\x80\0\0" + bytes(4) + socket.inet_aton("203.0.113.9"), who)
        elif kind == "pmp" and len(q) == 12:
            inside, life = struct.unpack(">H", q[4:6])[0], struct.unpack(">I", q[8:12])[0]
            LOG.append(("PMP", life))
            sock.sendto(b"\0\x81\0\0" + bytes(4) + struct.pack(">HHI", inside, inside if life else 0, life), who)
        elif kind in ("pcp", "second", "pcp_no") and q[0] == 2:
            life, client = struct.unpack(">I", q[4:8])[0], socket.inet_ntoa(q[20:24])
            if kind == "pcp_no":
                sock.sendto(bytes([2, 0x81, 0, 2]) + bytes(56), who)
                continue
            LOG.append(("PCP", life, client))
            first = kind == "second" and client == "127.0.0.1"
            sock.sendto(bytes([2, 0x81, 0, 0]) + struct.pack(">II", life, 1) + bytes(12) + q[24:44] + bytes(10) + b"\xff\xff" + socket.inet_aton("127.0.0.77" if first else "203.0.113.9"), who)


def udp():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("127.0.0.1", 0))
    return s


def main():
    failed = 0
    for name, kind, ports, want, how in [
            ("router with UPnP", "open", (5000, 5000), "good", "UPnP"), ("router that only knows for ever", "forever", (5000, 5000), "good", "UPnP"),
            ("router with PCP", "pcp", (5000, 5001), "good", "PCP"), ("router with NAT-PMP", "pmp", (5000, 5001), "good", "NAT-PMP"),
            ("PCP refuses, UPnP works", "pcp_no", (5000, 5000), "good", "UPnP"), ("two routers in a row", "second", (5000, 5000), "good", "PCP, PCP for the second router"),
            ("UPnP behind the provider's router", "double", (5000, 5000), "likely", "UPnP"), ("no UPnP, one door for all", "none", (5000, 5000), "likely", ""),
            ("UPnP refused, a new door for everybody", "refuses", (5000, 5001), "hard", ""), ("only one server answers", "none", (5000, 0), "likely", ""),
            ("firewall", "none", (0, 0), "blocked", "")]:
        LOG.clear()
        Router.kind = kind
        web = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Router)
        threading.Thread(target=web.serve_forever, daemon=True).start()
        search, a, b, ask = udp(), udp(), udp(), udp()
        for f, args in ((ssdp, (search, web.server_port, "none" if kind in ("pcp", "pmp", "second") else kind)), (stun, (a, ports[0])), (stun, (b, ports[1])), (pcp, (ask, kind))):
            threading.Thread(target=f, args=args, daemon=True).start()
        out = subprocess.run([str(Path(sys.argv[1]).resolve()), "home"] + [str(s.getsockname()[1]) for s in (search, a, b, ask)], capture_output=True, text=True, timeout=60).stdout
        adds = [x for x in LOG if x[0] == "AddPortMapping" or (x[0] in ("PCP", "PMP") and x[1])]
        closes = [x for x in LOG if x[0] == "DeletePortMapping" or (x[0] in ("PCP", "PMP") and not x[1])]
        ok = f"verdict {want}" in out and f"how [{how}]" in out and "FAILED" not in out
        # Opened, renewed while the test waited, and every opening is taken back at the end
        ok &= len(adds) >= 2 and len(closes) == how.count(",") + 1 and LOG[-1] == closes[-1] if how else True
        if kind == "second":
            ok &= [x[2] for x in closes] == ["127.0.0.77", "127.0.0.1"]
        failed += not ok
        print(("ok   " if ok else "FAIL ") + name + f" ({len(adds)} times opened, {len(closes)} closed): " + out.strip().split("\n")[-1])
        if not ok:
            print(out, [x[:3] if x[0] in ("PCP", "PMP") else x[0] for x in LOG])
        web.shutdown()
        for s in (search, a, b, ask):
            s.close()
    print(f"{failed} failed")
    sys.exit(failed != 0)


main()
