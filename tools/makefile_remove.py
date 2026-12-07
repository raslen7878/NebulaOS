#!/usr/bin/env python3
"""Remove modules from the NebulaOS Makefile build.

usage: python3 makefile_remove.py name1 name2 ...
Each name is a core module without extension (e.g. quantum_sleep_mode).
Removes its object from every *_OBJS line, its source from every *_SRCS line,
and its compile rule. A backup is written to Makefile.bak.
"""
import re, sys, shutil

names = sys.argv[1:]
if not names:
    sys.exit(__doc__)

text = open('Makefile', encoding='utf-8').read()
shutil.copy('Makefile', 'Makefile.bak')

for n in names:
    # 1) compile rule block: header line, then its tab-indented lines, then a blank line
    rule = re.compile(r'^\$\(BUILD_DIR\)/' + re.escape(n) + r'\.o:.*\n(?:\t.*\n)*\n?', re.M)
    text, k = rule.subn('', text)
    # 2) object and source tokens inside list lines
    text = re.sub(r'[ \t]*\$\(BUILD_DIR\)/' + re.escape(n) + r'\.o\b', '', text)
    text = re.sub(r'[ \t]*\b[\w/]*/' + re.escape(n) + r'\.c\b(?=[ \t]|$)', '', text, flags=re.M)
    print(f'{n}: removed {k} rule block(s)')

# 3) drop list lines that became empty (e.g. "CORE_OBJS +=")
text = re.sub(r'^[A-Z_]+ \+=[ \t]*\n', '', text, flags=re.M)
open('Makefile', 'w', encoding='utf-8').write(text)
