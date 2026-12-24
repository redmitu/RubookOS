#!/bin/sh
# Headless boot smoke test: verifies the ISO boots cleanly without triple fault.
set -eu
cd "$(dirname "$0")/.."

iso=${1:-build/rubookos-0.2.0.iso}
qemu=${QEMU_SYSTEM_X86_64:-qemu-system-x86_64}

if [ ! -f "$iso" ]; then
    echo "ISO not found: $iso (run 'make iso' first)" >&2
    exit 1
fi
command -v "$qemu" >/dev/null || { echo "Missing $qemu" >&2; exit 1; }

serial_log=$(mktemp)
qemu_log=$(mktemp)
pid=""
cleanup() {
    if [ -n "$pid" ]; then
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
    rm -f "$serial_log" "$qemu_log"
}
trap cleanup EXIT INT TERM

"$qemu" -m 128M -cdrom "$iso" -display none \
    -serial "file:$serial_log" -no-reboot 2>"$qemu_log" &
pid=$!

ok=0
attempt=0
while [ "$attempt" -lt 100 ]; do
    if grep -q "RubookOS kernel initialization complete" "$serial_log" 2>/dev/null; then
        ok=1
        break
    fi
    if ! kill -0 "$pid" 2>/dev/null; then
        break
    fi
    sleep 0.2
    attempt=$((attempt + 1))
done

if [ "$ok" -ne 1 ]; then
    echo "FAIL: kernel did not finish initialization"
    echo "--- serial ---"; cat "$serial_log"
    echo "--- qemu ---"; cat "$qemu_log"
    exit 1
fi

if grep -Eq "Triple fault|KERNEL EXCEPTION|CPU Reset" "$serial_log" "$qemu_log"; then
    echo "FAIL: boot produced an exception or triple fault"
    cat "$serial_log" "$qemu_log"
    exit 1
fi

echo "PASS: RubookOS booted cleanly (GDT, IDT, PIC, PIT, keyboard, shell)."
