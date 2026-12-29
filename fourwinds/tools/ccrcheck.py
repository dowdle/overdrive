#!/usr/bin/env python3
"""jagc sometimes saves a pointer to the stack between a comparison and its branch: the MOVE destroys the flags.
Looks through 68000 assembler files for a branch that uses flags set by a store. python3 tools/ccrcheck.py FILE.s ...; exit 1 if found"""
import re, sys
SETS = re.compile(r'^(cmp|cmpi|cmpa|cmpm|tst|btst|bclr|bset|bchg)\b')
KEEPS = re.compile(r'^(movea|adda|suba|lea|pea|movem|exg|link|unlk|nop|s(t|f|hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le))\b')
BRANCH = re.compile(r'^(b|db|s)(hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le)\b')
bad = 0
for f in sys.argv[1:]:
    cmp_at = None; lost = None
    for n, l in enumerate(open(f, errors='replace'), 1):
        s = l.split(';')[0]
        if not s.strip(): continue
        if not s[0].isspace(): cmp_at = lost = None; continue
        op = s.split()[0]; op0 = op.split('.')[0]; arg = s.split(None, 1)[1].strip() if len(s.split()) > 1 else ''
        if BRANCH.match(op0):
            if lost: bad += 1; print(f'{f}:{n}: {op} after "{lost[1]}" (line {lost[0]}) destroyed the comparison in line {cmp_at}')
            continue
        if SETS.match(op0): cmp_at, lost = n, None
        elif KEEPS.match(op0) or op0.startswith('.') or (op0 in ('move', 'add', 'sub', 'addq', 'subq') and re.search(r',\s*(a[0-7]|sp)$', arg)): pass
        elif cmp_at and op0 == 'move' and re.match(r'a[0-7]\s*,', arg): lost = (n, s.strip())
        else: cmp_at = lost = None        # its own result is what the branch wants
sys.exit(bad > 0)
