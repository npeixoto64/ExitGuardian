#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 || ! -s "$1" ]]; then
    printf 'Usage: %s <nonempty-firmware.ihx>\n' "$0" >&2
    exit 2
fi

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
python3 "$script_dir/check_firmware.py" "$1"
python3 "$script_dir/../tests/validation/image.py" "$1" >&2 || printf 'Warning: profile of %s is unknown\n' "$1" >&2
command -v stm8flash >/dev/null
exec stm8flash -c stlinkv2 -p stm8l051f3 -s flash -w "$1"