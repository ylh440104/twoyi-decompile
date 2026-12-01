#!/usr/bin/env python3
"""Relocate the zygote socket paths inside libandroid_runtime for the container.

FileDescriptorAllowlist only accepts `/dev/socket/<name>` and /dev belongs to
(the read-only) host, so the seven literals are rewritten to /tmp/a17/s1/<name>
- same length, so the file can be patched in place - and zsockexec binds its
sockets there.
"""
import sys

OLD = b"/dev/socket/"
NEW = b"/tmp/a17/s1/"


def main(path):
    data = open(path, "rb").read()
    if NEW in data:
        print("already patched: %s" % path)
        return
    count = data.count(OLD)
    if count == 0:
        raise SystemExit("no /dev/socket/ literal in %s" % path)
    open(path, "wb").write(data.replace(OLD, NEW))
    print("rewrote %d socket paths in %s" % (count, path))




# Fork path fixes for an unprivileged container:
#  0x13a488  blr  x8            -> nop    (dup3() of -1 in DetachDescriptors is not fatal)
#  0x13bdf8  FileDescriptorInfo::GetSocketName -> mov w0,#1; ret
#  0x13c138  FileDescriptorAllowlist::IsAllowed -> mov w0,#1; ret
FORK_PATCHES = [
    (0x13A488, bytes.fromhex("00013fd6"), (0xD503201F).to_bytes(4, "little")),
    (0x13BDF8, bytes.fromhex("ff8303d1"), (0x52800020).to_bytes(4, "little")),
    (0x13BDFC, bytes.fromhex("fd7b0aa9"), (0xD65F03C0).to_bytes(4, "little")),
    (0x13C138, bytes.fromhex("ff8303d1"), (0x52800020).to_bytes(4, "little")),
    # unprivileged container: ignore prctl(PR_CAPBSET_DROP) and set_sched_policy EPERM
    (0x11BD84, bytes.fromhex("01010054"), (0x14000035).to_bytes(4, "little")),
    (0x11D984, bytes.fromhex("d8860035"), (0xD503201F).to_bytes(4, "little")),
    (0x13C13C, bytes.fromhex("fd7b0aa9"), (0xD65F03C0).to_bytes(4, "little")),
]


def patch_fork_path(path):
    data = bytearray(open(path, "rb").read())
    changed = 0
    for off, old, new in FORK_PATCHES:
        if bytes(data[off:off + 4]) == old:
            data[off:off + 4] = new
            changed += 1
    open(path, "wb").write(bytes(data))
    print("patched %d fork-path sites in %s" % (changed, path))


if __name__ == "__main__":
    target = sys.argv[1] if len(sys.argv) > 1 else "/system/lib64/libandroid_runtime.so"
    main(target)
    patch_fork_path(target)
