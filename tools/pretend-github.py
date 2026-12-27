#!/usr/bin/env python3
"""A pretend GitHub for testing Sortie Setup: the releases API and the
downloads, over HTTPS with a certificate of its own.

Usage: pretend-github.py <folder> [port]

<folder>/v1.2.3/ holds one release's files (and NOTES.md, if it has notes);
the server makes its SHA256SUMS. <folder>/ca.pem is the certificate to
trust (SSL_CERT_FILE). SLOW=<seconds> spreads each download over that long,
so there is time to look at the progress bar.
"""
import hashlib
import http.server
import json
import os
import ssl
import subprocess
import sys
import time

root = os.path.abspath(sys.argv[1])
port = int(sys.argv[2]) if len(sys.argv) > 2 else 8443
slow = float(os.environ.get("SLOW", "0"))
base = f"https://localhost:{port}"
ca, key = os.path.join(root, "ca.pem"), os.path.join(root, "key.pem")
if not os.path.exists(ca):
    subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "30", "-subj", "/CN=localhost",
                    "-addext", "subjectAltName=DNS:localhost", "-keyout", key, "-out", ca], check=True, capture_output=True)


def files(tag):
    folder = os.path.join(root, tag)
    out = {n: open(os.path.join(folder, n), "rb").read() for n in sorted(os.listdir(folder)) if n != "NOTES.md"}
    if "SHA256SUMS" not in out:
        out["SHA256SUMS"] = "".join(f"{hashlib.sha256(d).hexdigest()}  {n}\n" for n, d in out.items()).encode()
    return out


def releases():
    out = []
    for tag in sorted(t for t in os.listdir(root) if t.startswith("v")):
        notes = os.path.join(root, tag, "NOTES.md")
        out.append({
            "tag_name": tag, "draft": False, "prerelease": "-" in tag, "html_url": f"{base}/{tag}",
            "body": open(notes, encoding="utf-8").read() if os.path.exists(notes) else "",
            "assets": [{"name": n, "size": len(d), "browser_download_url": f"{base}/get/{tag}/{n}"} for n, d in files(tag).items()],
        })
    return out


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def answer(self, code, body, headers=()):
        self.send_response(code)
        for name, value in headers:
            self.send_header(name, value)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        if slow and len(body) > 100000:
            step = len(body) // 100 + 1
            for i in range(0, len(body), step):
                self.wfile.write(body[i:i + step])
                time.sleep(slow / 100)
        else:
            self.wfile.write(body)

    def do_GET(self):
        parts = self.path.split("?")[0].strip("/").split("/")
        if parts == ["releases"]:
            self.answer(200, json.dumps(releases()).encode(), [("Content-Type", "application/json")])
        elif parts[0] == "get":  # GitHub sends downloads on to another address
            self.answer(302, b"", [("Location", f"{base}/files/{parts[1]}/{parts[2]}")])
        elif parts[0] == "files" and parts[2] in files(parts[1]):
            self.answer(200, files(parts[1])[parts[2]])
        else:
            self.answer(404, b"no such thing")

    def log_message(self, *args):
        pass


server = http.server.ThreadingHTTPServer(("127.0.0.1", port), Handler)
context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
context.load_cert_chain(ca, key)
server.socket = context.wrap_socket(server.socket, server_side=True)
print(f"SORTIE_SETUP_RELEASES={base}/releases SSL_CERT_FILE={ca}", flush=True)
server.serve_forever()
