#!/usr/bin/env python3
"""Boot the firmware in QEMU and check its UART behaviour (used by CTest, locally and in CI).

Suites:
  boot   self-test output (startup code, SysTick, TIM2), then `quit` -> exit code 0
  shell  drives the UART shell: help, info, peek/poke of SRAM, bad input, quit 7 -> exit code 7
  timing TIM2 interrupt rate measured against the host wall clock must be 10 Hz +/- 15%
         (SysTick is only sanity-checked: QEMU's SysTick rate varies between launches)
  fault  `fault div0` must produce a UsageFault report with DIVBYZERO -> exit code 2
  all    all of the above (default)

Input is only sent after the firmware prints READY: QEMU's USART model drops bytes that
arrive before the receiver is enabled, so writing to stdin up-front would be flaky.
"""
import argparse
import os
import re
import selectors
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
TIMEOUT_S = 20


class Qemu:
    def __init__(self, elf: str):
        self.proc = subprocess.Popen(
            [os.path.join(HERE, "run_qemu.sh"), elf],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        self.out = b""
        self.sel = selectors.DefaultSelector()
        self.sel.register(self.proc.stdout, selectors.EVENT_READ)

    def _pump(self, deadline: float) -> bool:
        """Read whatever is available until deadline. Returns False on EOF."""
        for _ in self.sel.select(timeout=max(0.0, deadline - time.monotonic())):
            chunk = os.read(self.proc.stdout.fileno(), 4096)
            if not chunk:
                return False
            self.out += chunk
        return True

    def expect(self, text: str, timeout: float = TIMEOUT_S, start: int = 0) -> int:
        deadline = time.monotonic() + timeout
        needle = text.encode()
        while needle not in self.out[start:]:
            if time.monotonic() > deadline or not self._pump(deadline):
                raise AssertionError(f"timed out waiting for {text!r}")
        return self.out.index(needle, start) + len(needle)

    def send(self, line: str) -> int:
        """Send a command line; returns the output offset to search replies from."""
        pos = len(self.out)
        for ch in (line + "\r").encode():       # byte at a time, like a terminal
            self.proc.stdin.write(bytes([ch]))
            self.proc.stdin.flush()
        return pos

    def wait(self, timeout: float = TIMEOUT_S) -> int:
        deadline = time.monotonic() + timeout
        while self.proc.poll() is None and time.monotonic() < deadline:
            self._pump(min(deadline, time.monotonic() + 0.1))
        while self._pump(time.monotonic() + 0.1):   # drain the rest
            if self.proc.poll() is not None and not self.sel.select(timeout=0):
                break
        if self.proc.poll() is None:
            self.proc.kill()
            raise AssertionError("QEMU did not exit")
        return self.proc.returncode

    def text(self) -> str:
        return self.out.decode(errors="replace")

    def close(self):
        if self.proc.poll() is None:
            self.proc.kill()
            self.proc.wait()


def suite_boot(q: Qemu):
    pos = 0
    for line in ["BOOT OK", "DATA OK", "BSS OK", "TICK 1", "TICK 2", "TICK 3",
                 "TICK 4", "TICK 5", "TIM2 OK", "DONE", "READY"]:
        pos = q.expect(line, start=pos)          # also checks the ORDER of the lines
    q.send("quit")
    q.expect("BYE")
    rc = q.wait()
    assert rc == 0, f"exit code {rc}, expected 0"


def suite_shell(q: Qemu):
    q.expect("READY")
    p = q.send("help");                q.expect("peek <addr>", start=p)
    p = q.send("info");                q.expect("toolchain=", start=p)
    q.expect("sysclk=168000000", start=p)
    p = q.send("uptime");              q.expect("tim2_irqs=", start=p)
    # Write a pattern into high SRAM (unused, below the stack) and read it back.
    p = q.send("poke 0x2001f000 0xdeadbeef"); q.expect("ok", start=p)
    p = q.send("peek 0x2001f000");     q.expect("0x2001f000: 0xdeadbeef", start=p)
    p = q.send("peek 0x08000004");     q.expect("0x08000004: 0x08", start=p)  # reset vector -> flash
    p = q.send("peek 0x2001f001");     q.expect("usage: peek", start=p)        # unaligned rejected
    p = q.send("frobnicate");          q.expect("unknown command: frobnicate", start=p)
    p = q.send("x" * 80);              q.expect("error: line too long", start=p)
    p = q.send("quit 7");              q.expect("BYE", start=p)
    rc = q.wait()
    assert rc == 7, f"exit code {rc}, expected 7"


def suite_fault(q: Qemu):
    q.expect("READY")
    p = q.send("fault div0")
    q.expect("*** FAULT: UsageFault ***", start=p)
    q.expect("cause: DIVBYZERO", start=p)
    rc = q.wait()
    assert rc == 2, f"exit code {rc}, expected 2 (fault)"


def suite_timing(q: Qemu):
    """TIM2 (via NVIC) must fire at 10 Hz of host wall-clock time.

    This was first cross-checked against SysTick, but QEMU's SysTick intermittently runs at
    about half speed (seen in ~20% of launches under Docker on Apple Silicon, QEMU 8.2), while
    TIM2 tracked the wall clock every time. So the reference is time.monotonic(), and SysTick
    is only required to be alive.
    """
    def sample():
        p = q.send("uptime")
        q.expect("rx_dropped=", start=p)
        m = re.search(r"uptime_ms=(\d+) tim2_irqs=(\d+)", q.text()[p:])
        return time.monotonic(), int(m.group(1)), int(m.group(2))
    q.expect("READY")
    w0, ms0, t0 = sample()
    time.sleep(3.0)
    w1, ms1, t1 = sample()
    assert ms1 - ms0 > 500, f"SysTick barely advanced: {ms0} -> {ms1} ms"
    hz = (t1 - t0) / (w1 - w0)
    print(f"  TIM2 rate = {hz:.2f} Hz over {w1 - w0:.2f} s wall time "
          f"(SysTick advanced {ms1 - ms0} ms)")
    assert 8.5 <= hz <= 11.5, f"TIM2 at {hz:.2f} Hz, expected 10 Hz"
    q.send("quit")
    assert q.wait() == 0


SUITES = {"boot": suite_boot, "shell": suite_shell, "timing": suite_timing, "fault": suite_fault}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("elf", nargs="?", default="build/firmware.elf")
    ap.add_argument("--suite", choices=[*SUITES, "all"], default="all")
    ap.add_argument("-v", "--verbose", action="store_true", help="print UART output on success too")
    args = ap.parse_args()

    names = list(SUITES) if args.suite == "all" else [args.suite]
    failed = 0
    for name in names:
        q = Qemu(args.elf)
        try:
            SUITES[name](q)
            print(f"PASS: {name}")
            if args.verbose:
                print(q.text())
        except AssertionError as e:
            failed += 1
            print(f"FAIL: {name}: {e}\n--- UART output ---\n{q.text()}\n-------------------")
        finally:
            q.close()
    print(f"{len(names) - failed}/{len(names)} suites passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
