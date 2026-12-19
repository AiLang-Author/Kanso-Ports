#!/usr/bin/python3
"""Copy the host libraries Kasen needs into a package directory.

The guest image has no glib, sndfile, or samplerate, and its libstdc++
does not provide GLIBCXX_3.4.32. These libraries are the host copies.
Their glibc symbol versions stop at 2.38, which the guest has. libbe,
libkanso, and libasound are not copied: the guest already has them.
"""

import os
import shutil
import subprocess
import sys

SEEDS = (
    "/lib/x86_64-linux-gnu/libgio-2.0.so.0",
    "/lib/x86_64-linux-gnu/libgobject-2.0.so.0",
    "/lib/x86_64-linux-gnu/libglib-2.0.so.0",
    "/lib/x86_64-linux-gnu/libsamplerate.so.0",
    "/lib/x86_64-linux-gnu/libsndfile.so.1",
    "/usr/lib/x86_64-linux-gnu/libstdc++.so.6",
    "/lib/x86_64-linux-gnu/libgcc_s.so.1",
)
SKIP = {
    "libc.so.6",
    "libm.so.6",
    "ld-linux-x86-64.so.2",
    "libdl.so.2",
    "libpthread.so.0",
    "librt.so.1",
    "libbe.so",
    "libkanso.so",
    "libkanso_media_plugin.so",
    "libasound.so.2",
}


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: pack-hostlibs.py DEST")
    dest = sys.argv[1]
    os.makedirs(dest, exist_ok=True)
    seen = set()
    queue = list(SEEDS)
    copied = []
    while queue:
        path = queue.pop()
        if not os.path.exists(path):
            sys.exit("missing " + path)
        real = os.path.realpath(path)
        name = os.path.basename(path)
        if real in seen or name in SKIP:
            continue
        seen.add(real)
        shutil.copyfile(real, os.path.join(dest, name))
        os.chmod(os.path.join(dest, name), 0o644)
        copied.append(name)
        out = subprocess.check_output(["ldd", real], text=True, errors="replace")
        for line in out.splitlines():
            if "=>" not in line:
                continue
            rhs = line.split("=>", 1)[1].strip().split()
            if not rhs or not rhs[0].startswith("/"):
                continue
            queue.append(rhs[0])
    if not copied:
        sys.exit("no libraries copied")
    print("kasen host libs:", " ".join(sorted(copied)))


if __name__ == "__main__":
    main()
