#!/usr/bin/env python3
"""Insert dbg() progress markers before every early-init step in kernel/kernel.c.
Run from the NebulaOS folder. Writes kernel/kernel.c.bak first. Safe to run twice."""
import re, shutil, sys

path = sys.argv[1] if len(sys.argv) > 1 else 'kernel/kernel.c'
text = open(path, encoding='utf-8').read()
shutil.copy(path, path + '.bak')

steps = [
    ('serial_init();',            'S0: kernel_main start'),
    ('if (framebuffer_init() == 0) {', 'S1: framebuffer_init'),
    ('gdt_init();',               'S2: gdt_init'),
    ('idt_init();',               'S3: idt_init'),
    ('pic_init();',               'S4: pic_init'),
    ('memory_init();',            'S5: memory_init'),
    ('cpu_init();',               'S6: cpu_init'),
    ('pit_init(100);',            'S7: pit_init'),
    ('kbd_init();',               'S8: kbd_init'),
    ('ata_init();',               'S9: ata_init'),
    ('if (disk_fs_init() == 0) {', 'S10: disk_fs_init'),
    ('fs_init();',                'S11: fs_init'),
    ('syscall_init();',           'S12: syscall_init'),
    ('scheduler_init();',         'S13: scheduler_init'),
    ('process_init();',           'S14: process_init'),
    ('ipc_init();',               'S15: ipc_init'),
    ('page_fault_init();',        'S16: page_fault_init'),
    ('vgacon_init();',            'S17: vgacon_init'),
]

for code, label in steps:
    marker = 'dbg("%s");' % label
    pat = re.compile(r'^(    )' + re.escape(code) + r'[ \t]*$', re.M)
    if marker in text:
        print('already there:', label); continue
    new, k = pat.subn(lambda m: m.group(1) + marker + '\n' + m.group(0), text, count=1)
    print(('added   ' if k else 'NOT FOUND ') + label)
    text = new

open(path, 'w', encoding='utf-8').write(text)
