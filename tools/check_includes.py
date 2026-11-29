#!/usr/bin/env python3
"""Checks that every #include "..." under src/ resolves the way PlatformIO would resolve it
(relative to the including file, or relative to src/ or lib/*). Exits non-zero on errors."""
import os, re, sys, glob
root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
src = os.path.join(root, "src")
libdirs = [d for d in glob.glob(os.path.join(root, "lib", "*")) if os.path.isdir(d)]
libdirs += [os.path.join(d, "src") for d in libdirs]
bad = 0
for dp, _, fs in os.walk(src):
    for f in fs:
        if not f.endswith((".h", ".cpp", ".c")): continue
        p = os.path.join(dp, f)
        for n, line in enumerate(open(p, errors="ignore"), 1):
            m = re.match(r'\s*#\s*include\s+"([^"]+)"', line)
            if not m: continue
            inc = m.group(1)
            cands = [os.path.join(dp, inc), os.path.join(src, inc)] + [os.path.join(d, inc) for d in libdirs]
            if not any(os.path.exists(c) for c in cands):
                # secrets.h is optional (__has_include)
                if inc.endswith("secrets.h"): continue
                print("%s:%d: include not found: %s" % (os.path.relpath(p, root), n, inc)); bad += 1
sys.exit(1 if bad else 0)
