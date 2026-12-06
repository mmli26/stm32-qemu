#!/usr/bin/env python3
"""Keep the Keil MDK project honest without a Windows/uVision machine.

Checks, from Linux/CI:
  1. keil/*.uvprojx parses, targets the STM32F405RGTx, uses Arm Compiler 6, links with
     the scatter file, and lists exactly the same C sources as the CMake firmware target.
  2. keil/stm32f405.sct describes the same memory map and minimum stack as src/linker.ld.
  3. The armclang code path (#if TOOLCHAIN_ARMCLANG) compiles warning-free for both uVision
     targets with clang pretending to be armclang (-D__ARMCC_VERSION), and the objects have
     what armlink needs: a 98-entry "RESET" section, references to __main and
     Image$$ARM_LIB_STACK$$ZI$$Limit, and (hardware target) no semihosting.

Step 3 is a *front-end* check: armclang is LLVM-based, so clang accepts the same GNU C,
attributes and inline asm, but it is not a substitute for building in Keil (armlink and
the Arm C library are not exercised). Skipped if clang is not installed.
"""
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KEIL = ROOT / "keil"
failures = 0


def check(cond: bool, msg: str):
    global failures
    print(("  ok   " if cond else "  FAIL ") + msg)
    if not cond:
        failures += 1


def cmake_firmware_sources() -> set[str]:
    txt = (ROOT / "CMakeLists.txt").read_text()
    portable = re.search(r"set\(PORTABLE_SOURCES([^)]*)\)", txt).group(1).split()
    exe = re.search(r"add_executable\(firmware([^)]*)\)", txt).group(1).split()
    srcs = [s for s in exe if s.endswith(".c")] + portable
    return {Path(s).name for s in srcs}


def check_project() -> list[dict]:
    print("[1] uVision project")
    proj = next(KEIL.glob("*.uvprojx"))
    root = ET.parse(proj).getroot()
    targets = []
    want = cmake_firmware_sources()
    for t in root.iter("Target"):
        name = t.findtext("TargetName")
        check(t.findtext(".//Device") == "STM32F405RGTx", f"{name}: device STM32F405RGTx")
        check(t.findtext("uAC6") == "1", f"{name}: Arm Compiler 6 (armclang)")
        check(t.findtext(".//LDads/umfTarg") == "0", f"{name}: links with a scatter file")
        sct = t.findtext(".//LDads/ScatterFile")
        check((KEIL / sct.replace("\\", "/")).is_file(), f"{name}: scatter file {sct} exists")
        paths = [f.text.replace("\\", "/") for f in t.iter("FilePath")]
        missing = [p for p in paths if not (KEIL / p).resolve().is_file()]
        check(not missing, f"{name}: all {len(paths)} project files exist {missing or ''}")
        have = {Path(p).name for p in paths if p.endswith(".c")}
        check(have == want, f"{name}: C sources match CMake firmware target"
              + ("" if have == want else f" (only Keil: {have - want}, only CMake: {want - have})"))
        defines = t.findtext(".//Cads/VariousControls/Define").split()
        targets.append({"name": name, "defines": defines,
                        "includes": t.findtext(".//Cads/VariousControls/IncludePath")})
    return targets


def check_scatter():
    print("[2] scatter file vs GNU ld script")
    sct_lines = (KEIL / "stm32f405.sct").read_text().splitlines()[1:]   # drop the #! line
    pre = subprocess.run(["cc", "-E", "-P", "-x", "c", "-"], input="\n".join(sct_lines),
                         capture_output=True, text=True, check=True).stdout
    ld = (ROOT / "src/linker.ld").read_text()

    def num(expr: str) -> int:
        return eval(expr, {"__builtins__": {}})                        # simple arithmetic only

    flash_o, flash_l = (int(x, 0) for x in re.search(
        r"FLASH \(rx\)\s*: ORIGIN = (\w+), LENGTH = (\d+)K", ld).groups())
    ram_o, ram_l = (int(x, 0) for x in re.search(
        r"RAM\s+\(rwx\)\s*: ORIGIN = (\w+), LENGTH = (\d+)K", ld).groups())
    flash_l *= 1024
    ram_l *= 1024
    min_stack = int(re.search(r"_min_stack_size = (\w+);", ld).group(1), 0)

    m = re.search(r"LR_IROM1\s+(\S+)\s+(\S+)\s*\{", pre)
    check((num(m.group(1)), num(m.group(2))) == (flash_o, flash_l), "load region == linker.ld FLASH")
    check(re.search(r"\*\(RESET,\s*\+First\)", pre) is not None, "vector table (RESET) placed first")
    check("InRoot$$Sections" in pre, "__main/__scatterload kept in root region")
    rw = re.search(r"RW_IRAM1\s+(\S+)\s+\(([^)]*)\)", pre)
    rw_base, rw_len = num(rw.group(1)), num(rw.group(2))
    st = re.search(r"ARM_LIB_STACK\s+\(([^)]*)\)\s+EMPTY\s+-(\S+)", pre)
    st_top, st_len = num(st.group(1)), num(st.group(2))
    hp = re.search(r"ARM_LIB_HEAP\s+\(([^)]*)\)\s+EMPTY\s+(\S+)", pre)
    hp_base, hp_len = num(hp.group(1)), num(hp.group(2))
    check(rw_base == ram_o and st_top == ram_o + ram_l, "RAM regions span linker.ld RAM exactly")
    check(rw_base + rw_len == hp_base and hp_base + hp_len == st_top - st_len,
          "RW/ZI, heap and stack are contiguous and non-overlapping")
    check(st_len >= min_stack, f"stack {st_len:#x} >= linker.ld minimum {min_stack:#x}")


def check_armclang_path(targets: list[dict]):
    print("[3] armclang code path (clang front-end check)")
    clang = shutil.which("clang")
    sysroot_inc = Path("/usr/lib/arm-none-eabi/include")
    if not clang or not sysroot_inc.is_dir():
        print("  skip clang or arm-none-eabi headers not installed")
        return
    objdump = shutil.which("arm-none-eabi-objdump")
    nm = shutil.which("arm-none-eabi-nm")
    srcs = sorted((ROOT / "src").glob("*.c"))
    for t in targets:
        with tempfile.TemporaryDirectory() as tmp:
            flags = ["--target=arm-none-eabi", "-mcpu=cortex-m4", "-mthumb", "-mfloat-abi=soft",
                     "-std=gnu11", "-Oz", "-Wall", "-Wextra", "-Werror",
                     "-D__ARMCC_VERSION=6190000", "-isystem", str(sysroot_inc),
                     "-I", str(ROOT / "src")] + [f"-D{d}" for d in t["defines"]]
            ok = True
            for s in srcs:
                r = subprocess.run([clang, *flags, "-c", str(s), "-o", f"{tmp}/{s.stem}.o"],
                                   capture_output=True, text=True)
                if r.returncode:
                    ok = False
                    print(r.stderr)
            check(ok, f"{t['name']}: {len(srcs)} files compile with -Werror as armclang")
            if not ok or not objdump:
                continue
            hdr = subprocess.check_output([objdump, "-h", f"{tmp}/startup.o"], text=True)
            m = re.search(r"\bRESET\s+([0-9a-f]+)", hdr)
            check(m is not None and int(m.group(1), 16) == 98 * 4,
                  f"{t['name']}: RESET section holds 98 vectors (16 core + 82 IRQ)")
            check(".isr_vector" not in hdr, f"{t['name']}: no GNU .isr_vector section")
            syms = subprocess.check_output([nm, f"{tmp}/startup.o"], text=True)
            check(re.search(r"U __main\b", syms) is not None, f"{t['name']}: Reset_Handler calls __main")
            check("U Image$$ARM_LIB_STACK$$ZI$$Limit" in syms, f"{t['name']}: SP from ARM_LIB_STACK")
            check("_sidata" not in syms, f"{t['name']}: no GNU ld symbols referenced")
            dis = subprocess.check_output([objdump, "-d", f"{tmp}/semihost.o"], text=True)
            semi = "CONFIG_SEMIHOSTING=1" in t["defines"]
            check(("bkpt\t0x00ab" in dis) == semi,
                  f"{t['name']}: semihosting bkpt {'present' if semi else 'compiled out'}")
            if not semi:
                check("__use_no_semihosting" in syms,
                      f"{t['name']}: __use_no_semihosting guards the C library")


if __name__ == "__main__":
    tg = check_project()
    check_scatter()
    check_armclang_path(tg)
    print("KEIL CHECK " + ("PASS" if failures == 0 else f"FAIL ({failures})"))
    sys.exit(1 if failures else 0)
