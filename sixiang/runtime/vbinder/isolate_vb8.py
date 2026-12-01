#!/usr/bin/env python3
"""Build an isolated copy of Twoyi's 8.1 libbinder (with its userspace binder
driver) that can be dlopen()ed inside an Android 17 process.

Twoyi's libbinder.so is an Android 8.1 library whose clients and driver talk
the binder driver protocol over seqpacket sockets (bcs/bis).  Loading it into a
17 process would normally resolve its libutils/libc++/libbase imports against
the 17 ABI.  Instead, every non-libc dependency is copied and renamed with an
"l8b" prefix (same length, so DT_NEEDED strings can be patched in place),
forming a private 8.1 C++ world.  liblog is deliberately NOT isolated: its C
ABI is stable and the 17 logger works.

    python3 isolate_vb8.py <rootfs>/system/lib64 <out-lib64>
"""
import os
import re
import subprocess
import sys

KEEP = {"libc.so", "libm.so", "libdl.so", "liblog.so"}


def needed(path):
    out = subprocess.check_output(["readelf", "-d", path], text=True,
                                  stderr=subprocess.DEVNULL)
    return re.findall(r"Shared library: \[([^\]]+)\]", out)


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    src, out = sys.argv[1], sys.argv[2]
    seen, queue = set(), ["libbinder.so"]
    while queue:
        name = queue.pop()
        if name in seen or name in KEEP:
            continue
        path = os.path.join(src, name)
        if not os.path.exists(path):
            print("missing", name)
            continue
        seen.add(name)
        for dep in needed(path):
            if dep not in seen and dep not in KEEP:
                queue.append(dep)

    # "libbinder.so" -> "l8bbinder.so", same length.
    mapping = {n: "l8b" + n[3:] for n in seen}
    for name in sorted(seen):
        data = open(os.path.join(src, name), "rb").read()
        for old, new in mapping.items():
            assert len(old) == len(new)
            data = data.replace(old.encode(), new.encode())
        target = os.path.join(out, mapping[name])
        open(target, "wb").write(data)
        os.chmod(target, 0o755)
        print("wrote", target)


if __name__ == "__main__":
    main()