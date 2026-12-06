#!/usr/bin/env python3
"""Remove the four decorative modules from core/app_manager.c (includes + table entries).
Run from the NebulaOS folder. Writes core/app_manager.c.bak first."""
import re, shutil
p = 'core/app_manager.c'
shutil.copy(p, p + '.bak')
t = open(p, encoding='utf-8').read()

for inc in ('quantum_sleep_mode', 'anti_gravity_cooling', 'teleportation_transfer', 'time_dilation_mode'):
    t, k = re.subn(r'#include "\.\./include/' + inc + r'\.h"\n', '', t)
    print('include', inc, 'removed' if k else 'NOT FOUND')

for name in ('quantum-sleep', 'anti-gravity', 'teleport', 'time-dilation'):
    t, k = re.subn(r'    \{\n\s*\.name = "' + re.escape(name) + r'",\n(?:        \..*\n)+    \},\n', '', t)
    print('entry', name, 'removed' if k else 'NOT FOUND')

open(p, 'w', encoding='utf-8').write(t)
