#!/usr/bin/env python3
"""Make the generated Android 17 linker config usable inside the container.

`linkerconfig --target /linkerconfig` writes a config for a real device.  In
the container every APEX lives under /tmp/a17apex and the process' libraries
end up in one namespace while ART loads boot-classpath JNI libraries in
another.  Bionic then loads a second copy of libc, and libc's IE-model TLS
relocations are rejected for dlopened libraries:

    TLS symbol "" in dlopened ".../libc.so" ... using IE access model

This script patches the config so that the namespace that already holds libc
is linked into every namespace that loads libraries:

* the executable's own namespace keeps libc (`default`),
* `system` and the APEX namespaces link to it with an explicit shared_libs
  list (bionic refuses a link without one),
* `default` can reach back into `system`.

Usage: fix_ld_config.py /linkerconfig/ld.config.txt
"""
import sys


def shared_libs_value(lines):
    for line in lines:
        if line.startswith('namespace.default.link.system.shared_libs = '):
            return line.split(' = ', 1)[1]
    raise SystemExit('no default->system shared_libs list to copy')


def main(path):
    lines = open(path).read().split('\n')
    libs = shared_libs_value(lines)
    section_end = lines.index('[vendor]') if '[vendor]' in lines else len(lines)

    out = []
    for i, line in enumerate(lines):
        # The hand-edited permitted.paths line used to overwrite the base path.
        if line.startswith('namespace.default.permitted.paths = /tmp/a17apex'):
            out.append('namespace.default.permitted.paths = /system/${LIB}')
            out.append('namespace.default.permitted.paths += /tmp/a17apex')
            out.append(line.replace('namespace.default.permitted.paths = /tmp/a17apex:', 'namespace.default.permitted.paths += ', 1))
            continue
        out.append(line)
        if i >= section_end:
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
    open(path, 'w').write('\n'.join(out))
    print('patched', path)


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else '/linkerconfig/ld.config.txt')
