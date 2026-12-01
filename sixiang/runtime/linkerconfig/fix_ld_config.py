#!/usr/bin/env python3
"""Make the generated Android 17 linker config usable inside the container.

`linkerconfig --target /linkerconfig` writes a config for a real device.  In the
container every APEX lives under /tmp/a17apex and the process' libraries end up
in one namespace while ART loads boot-classpath JNI libraries in another.
Bionic then loads a second copy of libc and rejects libc's IE-model TLS
relocations for dlopened libraries.

This script:

* keeps the base `namespace.default.permitted.paths = /system/${LIB}` entry;
* links every namespace that loads libraries to the one that already holds
  libc (`default`), with an explicit shared_libs list (bionic refuses a link
  without one);
* creates a namespace per APEX that has a javalib/lib64 directory, because ART
  asks the linker for `com_android_<apex>` when a boot-classpath class calls
  System.loadLibrary.

Usage: fix_ld_config.py /linkerconfig/ld.config.txt
"""
import glob
import os
import sys


ART_LIBS = (
    'libnativehelper.so:libnativeloader.so:libnativebridge.so:libopenjdkjvm.so:'
    'libopenjdk.so:libjavacore.so:libart.so:libartbase.so:libdexfile.so:'
    'libprofile.so:libsigchain.so:libc++.so:libbase.so:libandroid.so:libjnigraphics.so:'
    'libz.so:libcrypto.so:libssl.so:libicuuc.so:libicui18n.so:libnativewindow.so:'
    'libmediandk.so:libsync.so:libcutils.so:libutils.so:libbinder.so:libbinder_ndk.so:'
    'libhardware.so:libui.so:libgui.so:libprotobuf-cpp-lite.so:libstatslog.so'
)


REQUIRED_LIBS = ART_LIBS.split(':')


def shared_libs_value(lines):
    for line in lines:
        if line.startswith('namespace.default.link.system.shared_libs = '):
            libs = line.split(' = ', 1)[1].split(':')
            have = set(libs)
            for lib in REQUIRED_LIBS:
                if lib not in have:
                    libs.append(lib)
            return ':'.join(libs)
    raise SystemExit('no default->system shared_libs list to copy')


def link_namespaces(lines, libs):
    end = lines.index('[vendor]') if '[vendor]' in lines else len(lines)
    out = []
    for i, line in enumerate(lines):
        if line.startswith('namespace.default.permitted.paths = /tmp/a17apex'):
            out.append('namespace.default.permitted.paths = /system/${LIB}')
            out.append('namespace.default.permitted.paths += /tmp/a17apex')
            out.append(line.replace('namespace.default.permitted.paths = /tmp/a17apex:',
                                    'namespace.default.permitted.paths += ', 1))
            continue
        out.append(line)
        if i >= end:
            continue
        if line == 'namespace.default.visible = true':
            out.append('namespace.default.links = system')
            out.append('namespace.default.link.system.shared_libs = ' + libs)
        elif line == 'namespace.system.visible = true':
            out.append('namespace.system.links = default')
            out.append('namespace.system.link.default.shared_libs = ' + libs)
        elif line.startswith('namespace.com_android_') and line.endswith('.visible = true'):
            ns = line.split('.')[1]
            out.append('namespace.%s.links = default' % ns)
            out.append('namespace.%s.link.default.shared_libs = %s' % (ns, libs))
        elif line == 'namespace.com_android_art.search.paths = /apex/com.android.art/lib64':
            out.append('namespace.com_android_art.search.paths += /system/lib64')
            out.append('namespace.com_android_art.search.paths += /apex/com.android.i18n/lib64')
        elif line == 'namespace.com_android_art.permitted.paths = /apex/com.android.art':
            out.append('namespace.com_android_art.permitted.paths += /system')
            out.append('namespace.com_android_art.permitted.paths += /apex')
            out.append('namespace.com_android_art.permitted.paths += /tmp/a17apex')
    return out


def add_apex_namespaces(lines, libs):
    end = lines.index('[vendor]') if '[vendor]' in lines else len(lines)
    have = set()
    for line in lines[:end]:
        if line.startswith('namespace.') and '.isolated =' in line:
            have.add(line.split('.')[1])
    extra = []
    for d in sorted(glob.glob('/apex/com.android.*')):
        name = d.rsplit('/', 1)[-1]
        ns = name.replace('.', '_')
        if ns in have:
            continue
        if not (os.path.isdir(d + '/lib64') or os.path.isdir(d + '/javalib')):
            continue
        extra.append('namespace.%s.isolated = false' % ns)
        extra.append('namespace.%s.visible = true' % ns)
        if os.path.isdir(d + '/lib64'):
            extra.append('namespace.%s.search.paths = %s/lib64' % (ns, d))
        extra.append('namespace.%s.permitted.paths = %s' % (ns, d))
        extra.append('namespace.%s.links = default' % ns)
        extra.append('namespace.%s.link.default.shared_libs = %s' % (ns, libs))
    if extra:
        lines = list(lines)
        lines[end:end] = extra
    # bionic only creates the namespaces listed in additional.namespaces.
    names = []
    import re as _re
    for line in lines:
        m = _re.match(r'namespace\.([A-Za-z0-9_]+)\.', line)
        if m and m.group(1) != 'default' and m.group(1) not in names:
            names.append(m.group(1))
    out = []
    for line in lines:
        if line.startswith('additional.namespaces = '):
            cur = [x for x in line.split(' = ', 1)[1].split(',') if x]
            for n in names:
                if n not in cur:
                    cur.append(n)
            out.append('additional.namespaces = ' + ','.join(cur))
        else:
            out.append(line)
    return out, len(extra) // 6


def main(path):
    lines = open(path).read().split('\n')
    libs = shared_libs_value(lines)
    lines = link_namespaces(lines, libs)
    lines, added = add_apex_namespaces(lines, libs)
    open(path, 'w').write('\n'.join(lines))
    print('patched %s (%d apex namespaces added)' % (path, added))


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else '/linkerconfig/ld.config.txt')
