#!/usr/bin/env python3
"""tools/patchmake.py ORIGINAL PATCH.ips SIZE OUT: what patch.h must make in memory, for the tests only."""
import sys
b = open(sys.argv[2], 'rb').read(); s = bytearray(open(sys.argv[1], 'rb').read()); n = int(sys.argv[3], 0); s += bytes(max(0, n - len(s))); i = 5
while b[i:i + 3] != b'EOF':
    o = int.from_bytes(b[i:i + 3], 'big'); k = int.from_bytes(b[i + 3:i + 5], 'big'); i += 5
    if k: s[o:o + k] = b[i:i + k]; i += k
    else: k = int.from_bytes(b[i:i + 2], 'big'); s[o:o + k] = b[i + 2:i + 3] * k; i += 3
open(sys.argv[4], 'wb').write(s[:n])
