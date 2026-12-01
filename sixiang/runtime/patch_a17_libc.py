#!/usr/bin/env python3
"""Point Android 17 bionic's property area at an inherited directory fd.

The host app cannot mount over /dev. The property path is a fixed 19-byte
string; /proc/self/fd/3//// is also 19 bytes, so the guest libc can be patched
without changing any offsets. The runtime opens the guest property directory
and keeps it on fd 3 before starting the guest.

    python3 patch_a17_libc.py system/lib64/libc.so
"""
import sys

OLD = b"/dev/__properties__"
NEW = b"/proc/self/fd/3////"

def main():
    path = sys.argv[1]
    data = open(path, "rb").read()
    n = data.count(OLD)
    if n == 0:
        raise SystemExit("no %s in %s" % (OLD.decode(), path))
    if len(OLD) != len(NEW):
        raise SystemExit("length mismatch")
    open(path, "wb").write(data.replace(OLD, NEW))
    print("patched %d occurrence(s) in %s" % (n, path))

if __name__ == "__main__":
    main()