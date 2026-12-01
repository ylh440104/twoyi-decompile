#!/usr/bin/env python3
"""Point Android 17 bionic's property area at an inherited directory fd.

The host app cannot mount over /dev.  The property directory path is a fixed
19-byte string; /proc/self/fd/3//// is also 19 bytes, so libc can be patched
without changing any offsets.  The runtime opens the guest property directory
and keeps it on fd 3 before starting the guest.

There is a second, less obvious blocker: bionic refuses to map a property area
owned by anyone but root (uid 0/gid 0, not group/other writable).  Guest files
live under the app's data directory, so they can never satisfy that check.
The check is bypassed in two places that map property areas read-only:

  PropertyInfoAreaFile::LoadPath  (property_info, the context tree)
  prop_area::map_fd_ro            (per-context areas and properties_serial)

This script applies all three changes.  Byte offsets are for the CP2A arm64
GSI (build 15430684); every site is guarded by its expected instruction so a
different libc fails loudly instead of being silently corrupted.

    python3 patch_a17_libc.py system/lib64/libc.so
"""
import sys

OLD_PATH = b"/dev/__properties__"
NEW_PATH = b"/proc/self/fd/3////"

# (offset, expected, replacement, why)
PATCHES = [
    # PropertyInfoAreaFile::LoadPath: do not require uid/gid == 0 and do not
    # reject the regular-file mode bits.
    (0x7831C, bytes.fromhex("0801092a"), bytes.fromhex("1f2003d5"), "LoadPath uid/gid orr -> nop"),
    (0x78320, bytes.fromhex("e8010034"), bytes.fromhex("0f000014"), "LoadPath uid/gid cbz -> b +0x3c"),
    (0x78368, bytes.fromhex("e1fdff54"), bytes.fromhex("1f2003d5"), "LoadPath mode b.ne -> nop"),
    # prop_area::map_fd_ro: same ownership/mode gate for every context area
    # and for properties_serial.
    (0x79970, bytes.fromhex("0801092a"), bytes.fromhex("1f2003d5"), "map_fd_ro uid/gid orr -> nop"),
    (0x79974, bytes.fromhex("88010034"), bytes.fromhex("0c000014"), "map_fd_ro uid/gid cbz -> b +0x30"),
    (0x799B4, bytes.fromhex("41feff54"), bytes.fromhex("1f2003d5"), "map_fd_ro mode b.ne -> nop"),
]


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    path = sys.argv[1]
    data = bytearray(open(path, "rb").read())

    n = data.count(OLD_PATH)
    if n == 0:
        if NEW_PATH not in data:
            raise SystemExit("no %s in %s (not an Android 17 libc?)" %
                             (OLD_PATH.decode(), path))
        print("  property path already points at %s" % NEW_PATH.decode())
    else:
        if len(OLD_PATH) != len(NEW_PATH):
            raise SystemExit("property path length mismatch")
        data = bytearray(bytes(data).replace(OLD_PATH, NEW_PATH))

    for off, old, new, why in PATCHES:
        got = bytes(data[off:off + len(old)])
        if got != old:
            raise SystemExit("%s: unexpected bytes at %#x: %s (want %s)" %
                             (path, off, got.hex(), old.hex()))
        data[off:off + len(new)] = new
        print("  %#x %s" % (off, why))

    open(path, "wb").write(data)
    print("patched %d property path string(s) and %d ownership checks in %s" %
          (n, len(PATCHES), path))


if __name__ == "__main__":
    main()