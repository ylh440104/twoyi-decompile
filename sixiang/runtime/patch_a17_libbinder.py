#!/usr/bin/env python3
"""Relax an Android 17 libbinder debug check for the container.

`IPCThreadState::getServingStackPointer()` is used by a CHECK in the binder
transaction path; with the userspace driver the guard trips as soon as
servicemanager serves its first transaction
("Check failed: nullptr == IPCThreadState::self()->getServingStackPointer()").
Returning nullptr keeps the check happy.
"""
import sys

OFF = 0xA16A8  # _ZNK7android14IPCThreadState22getServingStackPointerEv
OLD = bytes.fromhex("00d040f9c0035fd6")
NEW = (0xD2800000).to_bytes(4, "little") + (0xD65F03C0).to_bytes(4, "little")


def main(path):
    data = bytearray(open(path, "rb").read())
    if bytes(data[OFF:OFF + 8]) == NEW:
        print("already patched: %s" % path)
        return
    if bytes(data[OFF:OFF + 8]) != OLD:
        raise SystemExit("unexpected bytes at %#x" % OFF)
    data[OFF:OFF + 8] = NEW
    open(path, "wb").write(bytes(data))
    print("patched getServingStackPointer in %s" % path)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "/system/lib64/libbinder.so")
