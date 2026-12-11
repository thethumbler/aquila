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
# dev and net use sys only through its services, not through the process
# layer's own headers (sys/proc.h, sys/sched.h...): the headers listed in
# SYS_SERVICES below.
#
# An `extern` declaration in a .c file is a violation too: a symbol that
# another file defines belongs in a header, as an accessor or a registration,
# or a subsystem's own header for its own counters. Those are listed in the
# baseline as "<file> extern:<name>".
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

# what dev and net may include of sys: sleeping and waking, the caller, a
# process by its ID, user memory, job control, callouts, kernel threads,
# rebooting
SYS_SERVICES="sys/waitq.h sys/caller.h sys/pid.h sys/uaccess.h sys/jobctl.h sys/callout.h sys/kthread.h sys/reboot.h"

service() {     # header
    for h in $SYS_SERVICES; do
        [ "$h" = "$1" ] && return 0
    done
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
            allowed "$sub" "$to" || { echo "$f $header"; continue; }

            case "$sub:$to" in
                dev:sys|net:sys) service "$header" || echo "$f $header" ;;
            esac
        done
    done
done > "$found.inc"

# An `extern` in a .c file reaches into another file without the owner's
# header saying so: a subsystem's own symbols, and linker symbols, are the
# known ones; anything else belongs in a header (an accessor, or a
# registration).
for sub in core mm sys fs dev net; do
    for f in $(find kernel/$sub -name '*.c' 2>/dev/null | sort); do
        sed -n 's/^[[:space:]]*extern[[:space:]].*[ *]\([A-Za-z_0-9]*\)[[;(,].*/\1/p' "$f" |
        while read -r name; do echo "$f extern:$name"; done
    done
done >> "$found.inc"

sort -u "$found.inc" > "$found"; rm -f "$found.inc"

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
