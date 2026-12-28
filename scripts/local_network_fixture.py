#!/usr/bin/env python3
import argparse
import asyncio
import base64
import gzip
import json
import signal
import socket
import socketserver
import ssl
import struct
import threading
import zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

from websockets.asyncio.server import serve


class Server(ThreadingHTTPServer):
    daemon_threads = True

    # HTTPServer also looks up the address's host name, which takes seconds on macOS.
    def server_bind(self):
        socketserver.TCPServer.server_bind(self)
        self.server_name, self.server_port = self.server_address


def load_config(path, repo_root):
    config = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(config, dict) or set(config) - {"routes", "websocket_messages", "tls"}:
        raise ValueError("unknown fixture configuration keys")
    routes = config.get("routes", {})
    if not isinstance(routes, dict) or len(routes) > 128:
        raise ValueError("fixture routes must be a bounded object")
    for name, route in routes.items():
        if not isinstance(name, str) or not name.startswith("/") or not isinstance(route, dict) or set(route) - {"json", "asset"} or len(route) != 1:
            raise ValueError("invalid fixture route")
        if "asset" in route:
            asset = (repo_root / route["asset"]).resolve()
            asset.relative_to(repo_root.resolve())
            if not asset.is_file() or asset.stat().st_size > 8 * 1024 * 1024:
                raise ValueError("fixture asset unavailable or oversized")
    return config


async def run(config, repo_root, records):
    stop = asyncio.Event()
    loop = asyncio.get_running_loop()
    for number in (signal.SIGTERM, signal.SIGINT):
        signal.signal(number, lambda *_: loop.call_soon_threadsafe(stop.set))
    records_lock = threading.Lock()
    def record(value):
        with records_lock:
            with records.open("a", encoding="utf-8") as output:
                output.write(json.dumps(value) + "\n")
    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"
        hangs_up = False
        def log_message(self, *_args):
            pass
        def do_GET(self):
            self.respond()
        def do_POST(self):
            self.respond()
        def do_PUT(self):
            self.respond()
        def do_HEAD(self):
            self.respond()
        def respond(self):
            if self.hangs_up:
                self.close_connection = True
                return
            length = int(self.headers.get("Content-Length", 0))
            if not 0 <= length <= 32 * 1024 * 1024:
                self.send_error(413)
                return
            body = self.rfile.read(length)
            parsed = urlsplit(self.path)
            record({"path": parsed.path, "method": self.command, "headers": dict(self.headers), "connection": self.client_address[1], "body": base64.b64encode(body).decode()})
            status = 200
            headers = []
            content = b"fixture"
            if parsed.query.startswith("redirect-to="):
                status = 302
                headers.append(("Location", parse_qs(parsed.query)["redirect-to"][0]))
            elif parsed.path in config.get("routes", {}):
                route = config["routes"][parsed.path]
                if "json" in route:
                    content = json.dumps(route["json"]).encode()
                    headers.append(("Content-Type", "application/json"))
                else:
                    content = (repo_root / route["asset"]).read_bytes()
                    headers.append(("Content-Type", "image/png"))
            elif parsed.path == "/echo":
                content = body
            elif parsed.path == "/binary":
                headers.append(("cOnTeNt-TyPe", "application/octet-stream"))
                content = b"A\x00B\xff"
            elif parsed.path.startswith("/status/"):
                status = int(parsed.path.rsplit("/", 1)[-1])
                content = b"status"
            elif parsed.path == "/compressed":
                content = gzip.compress(b"compressed\x00payload")
                headers.append(("Content-Encoding", "gzip"))
            elif parsed.path == "/compressed/trailing":
                content = gzip.compress(b"compressed\x00payload") + b"trailing"
                headers.append(("Content-Encoding", "gzip"))
            elif parsed.path == "/compressed/corrupt":
                content = b"not compressed"
                headers.append(("Content-Encoding", "gzip"))
            elif parsed.path in ("/compressed/large", "/compressed/deflate"):
                compress = gzip.compress if parsed.path.endswith("large") else zlib.compress
                content = compress(b"x" * int(parse_qs(parsed.query)["bytes"][0]))
                headers.append(("Content-Encoding", "gzip" if parsed.path.endswith("large") else "deflate"))
            elif parsed.path == "/headers":
                content = json.dumps(self.headers.items()).encode()
            elif parsed.path == "/redirect-loop":
                status = 302
                headers.append(("Location", "/redirect-loop"))
            elif parsed.path == "/redirect-echo":
                status = int(parse_qs(parsed.query)["status"][0])
                headers.append(("Location", "/echo"))
            elif parsed.path == "/chunked":
                self.send_chunks([b"first ", b"x" * 200000, b" last"], ended=parsed.query != "truncated")
                return
            elif parsed.path == "/until-close":
                self.send_until_close(b"x" * 200000)
                return
            # Answers, then closes the connection when another request arrives on it.
            elif parsed.path.endswith("/hang-up-next"):
                self.hangs_up = True
            elif parsed.path == "/stalled":
                self.stall()
                return
            elif parsed.path == "/redirect":
                status = 302
                headers.extend([("Location", "/cookies"), ("Set-Cookie", "redirect=seen; Path=/; HttpOnly")])
            elif parsed.path == "/nested/query-redirect":
                if parsed.query == "page=2":
                    content = b"query redirect passed"
                else:
                    status = 302
                    headers.append(("Location", "?page=2"))
            elif parsed.path == "/relative-redirect":
                status = 302
                headers.append(("Location", "binary"))
            elif parsed.path == "/set-cookies":
                headers.extend([("Set-Cookie", "a=one; Path=/"), ("Set-Cookie", "b=two; Path=/; Max-Age=60")])
            elif parsed.path == "/cookies":
                content = self.headers.get("Cookie", "").encode()
            elif parsed.path == "/slow":
                delay = min(3.0, max(0.0, float(parse_qs(parsed.query).get("seconds", ["1"])[0])))
                threading.Event().wait(delay)
            elif parsed.path == "/reset":
                self.reset_connection()
                return
            elif parsed.path == "/large":
                content = b"x" * min(33 * 1024 * 1024, int(parse_qs(parsed.query).get("bytes", ["1024"])[0]))
            self.send_response(status)
            for key, value in headers:
                self.send_header(key, value)
            self.send_header("Content-Length", str(len(content)))
            self.end_headers()
            if self.command == "HEAD" or status in (204, 304):
                return
            try:
                self.wfile.write(content)
            except (BrokenPipeError, ConnectionResetError):
                pass
        def send_chunks(self, chunks, ended):
            self.send_response(200)
            self.send_header("Transfer-Encoding", "chunked")
            self.end_headers()
            if self.command == "HEAD":
                return
            for chunk in chunks:
                self.wfile.write(b"%x\r\n%s\r\n" % (len(chunk), chunk))
            if ended:
                self.wfile.write(b"0\r\nTrailer: ignored\r\n\r\n")
            else:
                self.close_connection = True
        # Only the end of the connection marks the end of this body.
        def send_until_close(self, content):
            self.send_response(200)
            self.send_header("Connection", "close")
            self.end_headers()
            self.wfile.write(content)
            # The client has read everything by the time the connection ends.
            threading.Event().wait(0.1)
            if isinstance(self.connection, ssl.SSLSocket):
                self.connection.unwrap()
        # Sends part of a response, then nothing until the client leaves.
        def stall(self):
            self.wfile.write(b"HTTP/1.1 200 OK\r\nContent-Length: 1024\r\n\r\npart")
            record({"stalled": "started"})
            try:
                self.connection.recv(1)
            except ConnectionResetError:
                pass
            record({"stalled": "closed"})
            self.close_connection = True
        # Sends part of a response, then a TCP reset.
        def reset_connection(self):
            self.wfile.write(b"HTTP/1.1 200 OK\r\nContent-Length: 1024\r\n\r\npart")
            self.connection.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
            socket.close(self.connection.detach())
            self.close_connection = True
    http = Server(("127.0.0.1", 0), Handler)
    http_thread = threading.Thread(target=http.serve_forever, daemon=True)
    http_thread.start()
    async def websocket(socket):
        record({"websocket": "connected", "protocol": socket.subprotocol})
        if socket.request.path == "/greeting":
            await socket.send("hello")
        async for message in socket:
            record({"websocket": "received", "binary": isinstance(message, bytes)})
            if message == "updates":
                for value in config.get("websocket_messages", []):
                    await socket.send(json.dumps(value))
            elif message == "flood":
                for start in range(0, 300, 32):
                    for index in range(start, min(start + 32, 300)):
                        await socket.send(str(index))
                    if min(start + 32, 300) < 300:
                        if await socket.recv() != "ack":
                            raise ValueError("flood acknowledgement missing")
            elif message == "oversized":
                await socket.send(b"x" * 2 * 1024 * 1024)
            elif message == "unclean":
                socket.transport.abort()
                return
            else:
                await socket.send(message)
    def refuse(connection, request):
        return connection.respond(403, "refused") if request.path == "/refused" else None
    https = None
    wss = None
    def serve_sockets(tls=None):
        return serve(websocket, "127.0.0.1", 0, ssl=tls, subprotocols=["fixture"], select_subprotocol=lambda connection, protocols: "fixture" if "fixture" in protocols else None, process_request=refuse, max_size=1024*1024)
    # The system accepts connections to this port, but nothing ever answers them.
    silent = socket.create_server(("127.0.0.1", 0))
    try:
        async with serve_sockets() as ws:
            readiness = {"http": f"http://127.0.0.1:{http.server_port}", "websocket": f"ws://127.0.0.1:{ws.sockets[0].getsockname()[1]}", "silent": f"tcp://127.0.0.1:{silent.getsockname()[1]}", "records": str(records)}
            if "tls" in config:
                tls = config["tls"]
                if set(tls) != {"certificate", "key", "ca"}:
                    raise ValueError("invalid TLS fixture keys")
                files = {}
                for name, value in tls.items():
                    files[name] = (repo_root / value).resolve()
                    files[name].relative_to(repo_root.resolve())
                context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
                context.load_cert_chain(files["certificate"], files["key"])
                https = Server(("127.0.0.1", 0), Handler)
                https.socket = context.wrap_socket(https.socket, server_side=True)
                threading.Thread(target=https.serve_forever, daemon=True).start()
                wss = await serve_sockets(context)
                readiness.update({"https": f"https://127.0.0.1:{https.server_port}", "wss": f"wss://127.0.0.1:{wss.sockets[0].getsockname()[1]}", "ca": str(files["ca"])})
            print(json.dumps(readiness), flush=True)
            await stop.wait()
    finally:
        silent.close()
        if wss:
            wss.close()
        if https:
            https.shutdown()
            https.server_close()
        http.shutdown()
        http.server_close()
        http_thread.join(timeout=5)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", type=Path, required=True)
    parser.add_argument("--repo-root", type=Path, required=True)
    parser.add_argument("--records", type=Path, required=True)
    args = parser.parse_args()
    asyncio.run(run(load_config(args.config, args.repo_root), args.repo_root, args.records))


if __name__ == "__main__":
    main()
