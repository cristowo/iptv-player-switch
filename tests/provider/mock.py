# Simulated Xtream provider: python3 mock.py PORT. Counts what the app asks for in /stats.
import http.server, json, struct, sys, time, urllib.parse as u, zlib, threading, collections, os
SLOW = float(os.environ.get("SLOW", "0")); BAD = os.environ.get("BAD")  # seconds before each list; BAD: answers 503
HARD = int(os.environ.get("HARD", "0")); down = [0]  # seconds of 503 after a live stream closes
N = {"live": 3000, "vod": 2000, "series": 400}
stats = collections.Counter(); conns = set(); t0 = time.time()
def png(i, w, h):
    c = bytes([(i * 53) % 200 + 40, (i * 97) % 200 + 40, (i * 151) % 200 + 40])
    row = b"\0" + c * w; d = b"\0" + b"\xff" * (3 * w)
    raw = b"".join(d if (y // 16) % 9 == i % 9 else row for y in range(h))
    ch = lambda t, b: struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    return b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + ch(b"IDAT", zlib.compress(raw, 1)) + ch(b"IEND", b"")
def api(q, base):
    a = q.get("action", [""])[0]
    if a.endswith("_categories"): return [{"category_id": str(i), "category_name": f"Categoria {i:02d}"} for i in range(20)]
    if a == "get_live_streams": return [{"num": i, "name": f"Canal {i:04d}", "stream_id": i, "stream_icon": f"{base}/img/l{i}.png", "category_id": "0" if i < 1200 else str(1 + i % 19)} for i in range(N["live"])]
    if a == "get_vod_streams": return [{"num": i, "name": f"Pelicula {i:04d} (20{i%25:02d})", "stream_id": 10000 + i, "stream_icon": f"{base}/img/p{i}.png", "category_id": str(i % 20), "rating": i % 10, "added": str(1700000000 + i), "container_extension": "mp4"} for i in range(N["vod"])]
    if a == "get_series": return [{"num": i, "name": f"Serie {i:03d}", "series_id": 50000 + i, "cover": f"{base}/img/p{5000+i}.png", "category_id": str(i % 20), "rating": 7, "genre": "Drama", "last_modified": "1700000000"} for i in range(N["series"])]
    if a == "get_series_info": return {"info": {"name": "Serie"}, "episodes": {str(s): [{"id": str(60000 + s * 100 + e), "episode_num": e, "title": f"Serie S{s:02d}E{e:02d}", "container_extension": "mp4", "info": {}} for e in range(1, 5)] for s in (1, 2)}}
    if a == "get_short_epg": return {"epg_listings": []}
    return {"user_info": {"auth": 1, "status": "Active", "exp_date": "1900000000", "max_connections": "2", "active_cons": "0"}, "server_info": {}}
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def log_message(self, *a): pass
    def send(self, body, ct="application/json"):
        self.send_response(200); self.send_header("Content-Type", ct); self.send_header("Content-Length", str(len(body))); self.end_headers(); self.wfile.write(body)
    def do_GET(self):
        p = u.urlparse(self.path); base = "http://" + self.headers["Host"]; stats["requests"] += 1
        if p.path == "/stats": return self.send(json.dumps({**stats, "img_conns": len(conns)}).encode())
        if p.path == "/reset": stats.clear(); conns.clear(); return self.send(b"{}")
        if p.path.startswith("/img/"):
            stats["img"] += 1; conns.add(self.client_address); k = p.path[5:-4]; time.sleep(.03)
            return self.send(png(int(k[1:]), *((500, 500) if k[0] == "l" else (600, 900))), "image/png")
        if p.path.startswith(("/live/", "/movie/", "/series/")):
            stats["open"] += 1
            if HARD and p.path.startswith("/live/") and time.time() < down[0]: stats["503"] += 1; self.send_response(503); self.send_header("Content-Length", "0"); self.end_headers(); return
            self.send_response(200); self.send_header("Content-Type", "video/mp2t"); self.send_header("Connection", "close"); self.end_headers(); self.close_connection = True
            # live streams run at playback speed and the server closes them after 12 s, like a flaky provider
            data = open("/t/v.ts", "rb").read(); n = len(data) // 60
            try:
                for i in range(12 if p.path.startswith("/live/") else 60): self.wfile.write(data[i*n:(i+1)*n]); self.wfile.flush(); time.sleep(1 if i > 1 else 0)
            except OSError: pass
            down[0] = time.time() + HARD
            return
        if p.path == "/list.m3u":
            return self.send(("#EXTM3U\n" + "".join(f'#EXTINF:-1 tvg-logo="{base}/img/l{i}.png" group-title="Grupo {i%8}",Canal {i:04d}\n{base}/live/{i}.ts\n' for i in range(600))).encode(), "audio/x-mpegurl")
        if SLOW and "get_" in p.query: time.sleep(SLOW)
        if BAD: self.send_response(503); self.send_header("Content-Length", "0"); self.end_headers(); return
        self.send(json.dumps(api(u.parse_qs(p.query), base)).encode())
class S(http.server.ThreadingHTTPServer): daemon_threads = True
S(("127.0.0.1", int(sys.argv[1])), H).serve_forever()
