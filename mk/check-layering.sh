#!/bin/sh
# Checks the kernel's layering: which subsystem includes which.
#
# A subsystem is a directory of kernel/ (core, mm, sys, fs, dev, net),
# with its headers in kernel/include/<name>/. The kernel's design is that
# a subsystem talks to another only through its public headers, and only
# in the directions below. An #include that goes another way is a
# concept of one layer in another, so it is a violation.
#
#   core   -> (nothing: the base everything else uses)
#   mm     -> core
#   sys    -> core mm fs        (processes own open files)
#   fs     -> core mm sys       (sleeping, the caller, user memory)
#   dev    -> core mm sys fs net
#   net    -> core mm sys fs
#
# sys and fs depend on each other, at this granularity: the system call
# layer is above the VFS, and the VFS sleeps and copies from user memory.
#
# core/main.c ties the subsystems together, and is left out. arch/ is
# the other side of the arch_*() contract, and isn't checked.
#
# Violations that were there when this check was written are listed in
# mk/layering.baseline ("<file> <header>"); the list should only shrink.
# A new violation fails the check, and so does a listed one that's gone
# (remove it from the list).
#
# Usage: mk/check-layering.sh [--update]   (--update rewrites the list)

cd "$(dirname "$0")/.." || exit 2

BASELINE=mk/layering.baseline

allowed() {     # from, to
    case "$1:$2" in
        mm:core|sys:core|sys:mm|sys:fs|fs:core|fs:mm|fs:sys) return 0 ;;
        dev:core|dev:mm|dev:sys|dev:fs|dev:net) return 0 ;;
        net:core|net:mm|net:sys|net:fs) return 0 ;;
    esac
    return 1
}

found=$(mktemp) || exit 2
trap 'rm -f "$found"' EXIT

for sub in core mm sys fs dev net; do
    for f in $(find kernel/$sub kernel/include/$sub -name '*.[ch]' 2>/dev/null | sort); do
        [ "$f" = kernel/core/main.c ] && continue

        sed -n 's/^[[:space:]]*#[[:space:]]*include[[:space:]]*<\([a-z_0-9]*\)\/\([^>]*\)>.*/\1 \1\/\2/p' "$f" |
        while read -r to header; do
            case "$to" in core|mm|sys|fs|dev|net) ;; *) continue ;; esac
            [ "$to" = "$sub" ] && continue
            allowed "$sub" "$to" || echo "$f $header"
        done
    done
done | sort -u > "$found"

if [ "$1" = "--update" ]; then
    cp "$found" "$BASELINE"
    echo "layering: $(wc -l < "$BASELINE") known violation(s) in $BASELINE"
    exit 0
fi

touch "$BASELINE"
new=$(comm -23 "$found" "$BASELINE")
gone=$(comm -13 "$found" "$BASELINE")
status=0

if [ -n "$new" ]; then
    echo "layering: includes that go against the subsystems' layering:"
    echo "$new" | sed 's/^/    /'
    status=1
fi

if [ -n "$gone" ]; then
    echo "layering: fixed, remove from $BASELINE (or run with --update):"
    echo "$gone" | sed 's/^/    /'
    status=1
fi

[ $status = 0 ] && echo "layering: ok ($(wc -l < "$BASELINE") known violation(s))"
exit $status
