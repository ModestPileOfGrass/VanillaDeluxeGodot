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


def udp():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("127.0.0.1", 0))
    return s


def main():
    failed = 0
    for name, kind, ports, want in [("router with UPnP", "open", (5000, 5000), "good"), ("router that only knows for ever", "forever", (5000, 5000), "good"),
                                    ("UPnP behind the provider's router", "double", (5000, 5000), "likely"), ("no UPnP, one door for all", "none", (5000, 5000), "likely"),
                                    ("UPnP refused, a new door for everybody", "refuses", (5000, 5001), "hard"), ("only one server answers", "none", (5000, 0), "likely"),
                                    ("firewall", "none", (0, 0), "blocked")]:
        LOG.clear()
        Router.kind = kind
        web = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Router)
        threading.Thread(target=web.serve_forever, daemon=True).start()
        search, a, b = udp(), udp(), udp()
        for f, args in ((ssdp, (search, web.server_port, kind)), (stun, (a, ports[0])), (stun, (b, ports[1]))):
            threading.Thread(target=f, args=args, daemon=True).start()
        out = subprocess.run([str(Path(sys.argv[1]).resolve()), "home"] + [str(s.getsockname()[1]) for s in (search, a, b)], capture_output=True, text=True, timeout=60).stdout
        actions = [x[0] for x in LOG]
        ok = f"verdict {want}" in out and (kind not in ("open", "forever") or actions[-1] == "DeletePortMapping") and "FAILED" not in out
        failed += not ok
        print(("ok   " if ok else "FAIL ") + name + ": " + out.strip().split("\n")[-1])
        if not ok:
            print(out, actions)
        web.shutdown()
        for s in (search, a, b):
            s.close()
    print(f"{failed} failed")
    sys.exit(failed != 0)


main()
