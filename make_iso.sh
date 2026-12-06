#!/usr/bin/env bash
set -e
make
cp build/nebula.elf iso/boot/nebula.elf
cmp build/nebula.elf iso/boot/nebula.elf
grub-mkrescue -o nebula.iso iso/
echo "nebula.iso ready"
