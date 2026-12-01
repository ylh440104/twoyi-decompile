#!/usr/bin/env python3
"""Range-based segmented downloader (the IDM pattern) for the Android 17 GSI.

Each worker owns a byte range, requests only that range, and writes at its
offset with pwrite. A dropped connection resumes from the last byte written,
so a 954 MB transfer does not restart.
"""
import hashlib
import os
import sys
import threading
import time
import urllib.request

UA = ("Mozilla/5.0 (Linux; Android 13) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/120.0 Mobile Safari/537.36")


def head(url):
    req = urllib.request.Request(url, headers={
        "User-Agent": UA, "Range": "bytes=0-0"})
    with urllib.request.urlopen(req, timeout=60) as r:
        cr = r.headers.get("Content-Range", "")
        if "/" not in cr:
            raise RuntimeError("server did not answer a range: %s" % cr)
        return int(cr.rsplit("/", 1)[1])


def worker(url, path, start, end, state, lock):
    pos = start
    tries = 0
    while pos <= end:
        try:
            req = urllib.request.Request(url, headers={
                "User-Agent": UA, "Range": "bytes=%d-%d" % (pos, end)})
            with urllib.request.urlopen(req, timeout=120) as r:
                if r.status != 206:
                    raise RuntimeError("http %d" % r.status)
                fd = os.open(path, os.O_WRONLY)
                try:
                    while True:
                        buf = r.read(256 * 1024)
                        if not buf:
                            break
                        os.pwrite(fd, buf, pos)
                        pos += len(buf)
                        with lock:
                            state["done"] += len(buf)
                            state["t"] = time.time()
                finally:
                    os.close(fd)
        except Exception as e:
            tries += 1
            if tries > 12:
                state["err"] = "%s @%d" % (e, pos)
                return
            time.sleep(min(2 * tries, 15))


def main():
    url = sys.argv[1]
    out = sys.argv[2]
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 8
    total = head(url)
    print("size %d, threads %d" % (total, n), flush=True)
    with open(out, "wb") as f:
        f.truncate(total)
    chunk = (total + n - 1) // n
    state = {"done": 0, "t": time.time(), "err": None}
    lock = threading.Lock()
    threads = []
    for i in range(n):
        s = i * chunk
        e = min(total - 1, (i + 1) * chunk - 1)
        if s > e:
            continue
        t = threading.Thread(target=worker,
                             args=(url, out, s, e, state, lock), daemon=True)
        t.start()
        threads.append(t)
    while any(t.is_alive() for t in threads):
        time.sleep(5)
        with lock:
            done, err = state["done"], state["err"]
        print("  %5.1f%%  %d/%d" % (done * 100.0 / total, done, total), flush=True)
        if err:
            print("ERR " + err, flush=True)
            sys.exit(2)
    size = os.path.getsize(out)
    print("size check %d/%d" % (size, total), flush=True)
    if size != total:
        sys.exit(3)
    h = hashlib.sha256()
    with open(out, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    print("sha256 " + h.hexdigest(), flush=True)


if __name__ == "__main__":
    main()