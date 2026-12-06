#!/usr/bin/env python3
"""Fail the build if flash or static RAM use exceeds a budget (catches silent size regressions).

Works on ELF files from arm-none-eabi-gcc and from armclang/armlink (Keil), since both
produce standard ELF that arm-none-eabi-size understands.

    check_size.py build/firmware.elf --flash 8192 --ram 1024 [--json size.json]
"""
import argparse
import json
import shutil
import subprocess
import sys


def section_sizes(elf: str, size_tool: str) -> tuple[int, int, int]:
    out = subprocess.check_output([size_tool, elf], text=True).splitlines()[1].split()
    text, data, bss = map(int, out[:3])
    return text, data, bss


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("elf", nargs="?", default="build/firmware.elf")
    ap.add_argument("--flash", type=int, default=8192, help="flash budget in bytes")
    ap.add_argument("--ram", type=int, default=1024, help="static RAM budget (.data+.bss) in bytes")
    ap.add_argument("--size-tool", default=shutil.which("arm-none-eabi-size") or "arm-none-eabi-size")
    ap.add_argument("--json", help="also write the numbers to this JSON file (for CI trend tracking)")
    args = ap.parse_args()

    text, data, bss = section_sizes(args.elf, args.size_tool)
    flash, ram = text + data, data + bss          # .data lives in flash and is copied to RAM
    ok = flash <= args.flash and ram <= args.ram
    print(f"flash={flash}B / {args.flash}B ({100 * flash / args.flash:.1f}%)  "
          f"ram={ram}B / {args.ram}B ({100 * ram / args.ram:.1f}%)  -> {'OK' if ok else 'OVER BUDGET'}")
    if args.json:
        with open(args.json, "w") as f:
            json.dump({"text": text, "data": data, "bss": bss, "flash": flash, "ram": ram,
                       "flash_budget": args.flash, "ram_budget": args.ram}, f, indent=2)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
