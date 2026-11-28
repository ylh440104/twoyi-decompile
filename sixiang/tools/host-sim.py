#!/usr/bin/env python3
"""Stand-in for the app: drives a guest wms the way MainActivity does.

The point of this script is to be able to exercise the guest side (init, the
window server, the window apps) without an emulator round trip. It speaks the
documented protocol:

    guest -> host   hello / bufok / frame / launch / win / req
    host -> guest   fbuf (+fd) / rel / tap / focus / text / clear / close

Usage:
    host-sim.py --ctl sx-test --w 320 --h 568 [--tap 44,72 ...] [--ppm out.ppm]

Run it next to a guest started like:

    SIXIANG_CTL=sx-test SIXIANG_ROOT=/tmp/g SIXIANG_LINKER=/tmp/g/ld.sh \
    SIXIANG_SELF=/tmp/g/sx SIXIANG_TOYBOX=/bin/echo SIXIANG_WM=sx-wm-test \
    /tmp/g/sx init
"""
import argparse
import array
import mmap
import os
import socket
import struct
import sys
import time


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ctl", default="sx-test")
    ap.add_argument("--w", type=int, default=320)
    ap.add_argument("--h", type=int, default=568)
    ap.add_argument("--slots", type=int, default=2)
    ap.add_argument("--fps", type=int, default=20)
    ap.add_argument("--tap", action="append", default=[])
    ap.add_argument("--close", action="append", default=[], help="seconds: send close")
    ap.add_argument("--drag", action="append", default=[],
                    help="seconds:x1,y1:x2,y2 -- drag a title bar")
    ap.add_argument("--svcs", type=float, default=0.0,
                    help="seconds: ask the guest for its service table")
    ap.add_argument("--keys", default="HELLO")
    ap.add_argument("--ppm", default="")
    ap.add_argument("--seconds", type=float, default=12.0)
    args = ap.parse_args()

    srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    srv.bind(b"\0" + args.ctl.encode())
    srv.listen(1)
    print("host: listening on @%s" % args.ctl, flush=True)

    conn, _ = srv.accept()
    conn.settimeout(0.2)
    print("host: guest connected", flush=True)

    size = args.w * args.h * 4
    fds, maps = [], []
    for _ in range(args.slots):
        fd = os.memfd_create("fb")
        os.ftruncate(fd, size)
        fds.append(fd)
        maps.append(mmap.mmap(fd, size))

    sent_slots = False
    taps = [(float(t.split(":")[0]), tuple(int(v) for v in t.split(":")[1].split(",")))
            for t in args.tap]
    tap_i = 0
    closes = sorted(float(c) for c in args.close)
    drags = []
    for d in args.drag:
        when, a, b = d.split(":")
        x1, y1 = (int(v) for v in a.split(","))
        x2, y2 = (int(v) for v in b.split(","))
        drags.append((float(when), x1, y1, x2, y2))
    drags.sort()
    drag_i = 0
    svcs_sent = False
    svc_lines = []
    close_i = 0
    t0 = time.time()
    frames = 0
    launches = []
    wins = []
    buf = b""
    ppm_written = False

    while time.time() - t0 < args.seconds:
        # 1. read whatever the guest said
        try:
            data = conn.recv(4096)
            if not data:
                print("host: guest closed the socket", flush=True)
                break
            buf += data
        except socket.timeout:
            pass
        except BlockingIOError:
            pass

        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            text = line.decode("utf-8", "replace")
            print("guest| " + text, flush=True)
            if text.startswith("hello ") and not sent_slots:
                for i, fd in enumerate(fds):
                    conn.sendmsg([("fbuf %d\n" % i).encode()],
                                 [(socket.SOL_SOCKET, socket.SCM_RIGHTS,
                                   array.array("i", [fd]))])
                conn.sendmsg([("text %s\n" % args.keys).encode()])
                # Hand over a (stand-in) binder fd the way the app does, so the
                # guest runs its raw-parcel probe against us.
                conn.sendmsg([b"binder\n"],
                             [(socket.SOL_SOCKET, socket.SCM_RIGHTS,
                               array.array("i", [fds[0]]))])
                sent_slots = True
            elif text.startswith("frame "):
                slot = int(text.split()[1])
                frames += 1
                try:
                    conn.sendall(("rel %d\n" % slot).encode())
                except OSError:
                    pass
            elif text.startswith("launch "):
                launches.append(text)
            elif text.startswith("svc "):
                print("host: " + text.strip(), flush=True)
                svc_lines.clear()
            elif text.startswith("svcitem "):
                svc_lines.append(text.strip())
            elif text.startswith("svcend"):
                print("host: service table -> " + ("; ".join(svc_lines) or "<empty>"), flush=True)
            elif text.startswith("prop ") or text.startswith("propitem ") or text.startswith("propend"):
                print("host: " + text.strip(), flush=True)
            elif text.startswith("win "):
                wins.append(text)
            elif text.startswith("req "):
                conn.sendall(b"req-ack\n")
            elif text.startswith("btxn "):
                # Stand-in for the host's raw binder relay (R8): answer
                # IServiceManager.listServices(0) with a String16 vector.
                parts = text.split(" ")
                code = int(parts[2]) if len(parts) > 2 else 0
                if code == 4:
                    names = ["activity", "package", "window", "input",
                             "power", "display", "media.camera"]
                    body = struct.pack("<i", len(names))
                    for nm in names:
                        body += struct.pack("<i", len(nm))
                        body += nm.encode("utf-16-le") + b"\x00\x00"
                    body += b"\x00" * ((4 - len(body) % 4) % 4)
                    conn.sendall(("btxr %d %s\n" % (len(body), body.hex())).encode())
                else:
                    conn.sendall(b"btxr 0\n")

        # 2. script the taps
        now = time.time() - t0
        if sent_slots and tap_i < len(taps) and now >= taps[tap_i][0]:
            x, y = taps[tap_i][1]
            print("host: tap %d,%d" % (x, y), flush=True)
            try:
                conn.sendall(("tap %d %d %d\n" % (x, y, tap_i + 1)).encode())
            except OSError:
                break
            tap_i += 1

        if sent_slots and args.svcs and not svcs_sent and now >= args.svcs:
            print("host: svcs", flush=True)
            try:
                conn.sendall(b"svcs\n")
                conn.sendall(b"props\n")
            except OSError:
                break
            svcs_sent = True

        if sent_slots and close_i < len(closes) and now >= closes[close_i]:
            print("host: close (the app's button)", flush=True)
            try:
                conn.sendall(b"close\n")
            except OSError:
                break
            close_i += 1

        if sent_slots and drag_i < len(drags) and now >= drags[drag_i][0]:
            _, x1, y1, x2, y2 = drags[drag_i]
            print("host: drag (%d,%d) -> (%d,%d)" % (x1, y1, x2, y2), flush=True)
            try:
                conn.sendall(("drag 0 %d %d\n" % (x1, y1)).encode())
                for k in range(1, 5):
                    conn.sendall(("drag 1 %d %d\n"
                                  % (x1 + (x2 - x1) * k // 4,
                                     y1 + (y2 - y1) * k // 4)).encode())
                conn.sendall(("drag 2 %d %d\n" % (x2, y2)).encode())
            except OSError:
                break
            drag_i += 1

        if args.ppm and not ppm_written and now > 3.0:
            snap = bytes(maps[0])
            colors = set()
            for i in range(0, len(snap) - 4, 4 * 97):
                colors.add(snap[i:i + 4])
            print("host: frame distinct colours=%d (sampled)" % len(colors), flush=True)
            with open(args.ppm, "wb") as f:
                f.write(b"P6\n%d %d\n255\n" % (args.w, args.h))
                row = bytearray()
                for y in range(args.h):
                    off = y * args.w * 4
                    for x in range(args.w):
                        px = snap[off + x * 4: off + x * 4 + 4]
                        row += bytes((px[2], px[1], px[0]))
                f.write(bytes(row))
            ppm_written = True
            continue

        time.sleep(0.01)

    print("host: frames=%d launches=%d wins=%d" % (frames, len(launches), len(wins)),
          flush=True)
    print("host: last wins: %s" % (wins[-3:] if wins else []), flush=True)
    ok = frames > 0 and len(launches) > 0
    print("HOSTSIM %s" % ("PASS" if ok else "FAIL"), flush=True)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())