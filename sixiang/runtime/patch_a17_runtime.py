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


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "/system/lib64/libandroid_runtime.so")
