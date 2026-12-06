#!/usr/bin/env bash
# Run from the NebulaOS project folder, with orphans.txt next to this script.
# Moves sources that the main Makefile never builds into archive/, then
# rebuilds and checks that the kernel is unchanged. Works on a git branch.
set -u

[ -f Makefile ] && [ -d kernel ] || { echo "Run this from the NebulaOS folder."; exit 1; }
[ -f orphans.txt ] || { echo "orphans.txt not found in this folder."; exit 1; }
git rev-parse --is-inside-work-tree >/dev/null 2>&1 || { echo "Not a git repo."; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "git status is not clean: commit or stash first."; exit 1; }

git switch -c cleanup 2>/dev/null || git switch cleanup || exit 1

echo "== Building the current tree (baseline)"
make clean >/dev/null 2>&1
if ! make >/tmp/build_before.log 2>&1; then
    echo "The baseline build fails, fix that first. Last lines:"
    tail -15 /tmp/build_before.log
    exit 1
fi
cp build/nebula.elf /tmp/nebula.before.elf
size /tmp/nebula.before.elf

move() {
    src="$1"
    [ -e "$src" ] || return 0
    mkdir -p "archive/$(dirname "$src")"
    git mv "$src" "archive/$src" 2>/dev/null || mv "$src" "archive/$src"
}

echo "== Archiving sources that are not built"
while IFS= read -r f; do
    [ -n "$f" ] && move "$f"
done < orphans.txt

echo "== Archiving host-side UI demos (ui/, os_ui/)"
move ui
move os_ui

echo "== Moving old reports to docs/archive"
mkdir -p docs/archive
for r in EXTREME_POWER_REPORT.md FINAL_ACHIEVEMENT_REPORT.md POWER_MANAGEMENT_REPORT.md \
         POWER_USAGE_GUIDE.md NEBULAOS_FULL_REPORT.md; do
    [ -e "$r" ] && { git mv "$r" "docs/archive/$r" 2>/dev/null || mv "$r" "docs/archive/$r"; }
done

echo "== Rebuilding"
make clean >/dev/null 2>&1
if ! make >/tmp/build_after.log 2>&1; then
    echo "BUILD BROKE after the move. Last lines:"
    tail -15 /tmp/build_after.log
    echo
    echo "To undo everything:  git reset --hard && git clean -fd"
    exit 1
fi

size build/nebula.elf
if cmp -s /tmp/nebula.before.elf build/nebula.elf; then
    echo "OK: the kernel binary is IDENTICAL to before."
else
    echo "The binary differs from the baseline (check the two size lines above)."
    echo "If the sizes match, it is probably a build timestamp. Test a boot in QEMU."
fi

echo
echo "Next:"
echo "  qemu-system-i386 -kernel build/nebula.elf -serial stdio -no-reboot"
echo "  git add -A && git commit -m 'Archive sources not built by the main Makefile'"
echo "  git push -u origin cleanup"
