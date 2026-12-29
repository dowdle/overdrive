#!/usr/bin/env python3
"""tools/mkhelp.py [VERSION]: help.txt -> help_text.h for the menu, and help.md, the same to read on a PC. Stops at lines or pages that do not fit."""
import re, sys
from pathlib import Path
P = Path(__file__).resolve().parent.parent; version = sys.argv[1] if len(sys.argv) > 1 else ''; topics = []
for no, l in enumerate((P / 'help.txt').read_text().replace('VERSION', version).split('\n'), 1):
    if l.startswith(';'): continue
    if l.startswith('# '): topics.append((l[2:], [[]])); continue
    if l == '---': topics[-1][1].append([]); continue
    n = len(l) - 2 * l.startswith('= ')
    if n > 51 or not l.isascii() or '\t' in l: sys.exit(f'help.txt {no}: too long ({n}) or not plain: {l}')
    topics[-1][1][-1].append(l)
lines = []; pages = []; first = []
for name, ps in topics:
    first.append(len(pages))
    for p in ps:
        while p and not p[-1]: p.pop()
        while p and not p[0]: p.pop(0)
        if len(p) > 14: sys.exit(f'help.txt, {name}: {len(p)} lines on a page, 14 fit')
        pages.append((len(lines), len(p), len(first) - 1)); lines += p
q = lambda s: '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
if len(topics) > 14: sys.exit('help.txt: more than 14 topics')
(P / 'help_text.h').write_text('/* made by tools/mkhelp.py from help.txt */\n' + f'#define TOPICS {len(topics)}\n#define PAGES {len(pages)}\n'
    + 'static const char *const topic_name[TOPICS] = {\n    ' + ',\n    '.join(q(t[0]) for t in topics) + ' };\n'
    + 'static const uint16_t topic_page[TOPICS + 1] = { ' + ', '.join(map(str, first + [len(pages)])) + ' };\n'
    + 'static const uint16_t page_at[PAGES][3] = { ' + ', '.join('{ %d, %d, %d }' % p for p in pages) + ' };        /* first line, lines, topic */\n'
    + 'static const char *const help_line[] = {\n    ' + ',\n    '.join(map(q, lines)) + ' };\n')
(P / 'help.md').write_text('# OverDrive: help\n\nThe same text as in the menu (button C).\n' + ''.join(f'\n## {n}\n\n```\n' + '\n\n'.join('\n'.join(l[2:].upper() if l.startswith('= ') else l for l in p) for p in ps) + '\n```\n' for n, ps in topics))
print(len(topics), 'topics', len(pages), 'pages', sum(map(len, lines)), 'characters')
n = int(re.search(r'#define HELP_CARD (\d+)', (P / 'import.h').read_text())[1])
if topics[n][0] != 'Games from the card': sys.exit('HELP_CARD in import.h is not the number of its topic')
