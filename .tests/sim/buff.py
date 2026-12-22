# .tests/sim/buff.py

"""
Buffer under interrupts in the simulator `mcusim`, on STM32G0 at 64MHz.

A thread counts messages, reads a full buffer and clears one,
the first two at the wrap of its indexes,
and the button interrupt brings a few messages at every instruction in turn.
Whatever waited has to read back as it was, and the buffer has to hold a full ring after that.

  py opencplc/develop/.tests/sim/buff.py [CORE]

`C:/Python/mcusim` has to be on `PYTHONPATH`. `CORE` is the Core to try, this one by default.
"""

import sys
from pathlib import Path
from tempfile import TemporaryDirectory
from mcusim import build, Image, STM32G0, IRQ0, MS
from xaeian import Print, fmt_count, fmt_path

HERE = Path(__file__).resolve().parent
SOURCES = (
  "lib/col/buff.c", "hal/stm32/sys/pwr.c", "hal/stm32g0/sys/pwr_g0.c",
  "hal/stm32g0/sys/irq_g0.c", "hal/stm32g0/sys/startup.c", "hal/stm32g0/inc/system_stm32g0xx.c",
)
TRIALS = ("count", "read", "clear") # in the order of the firmware
BUTTON = IRQ0 + 5 # EXTI0

def firmware(core:Path) -> Image:
  """`buff.c` on a Core."""
  folders = {
    header.parent for part in ("hal/arm", "hal/stm32", "hal/stm32g0", "lib")
    for header in (core / part).rglob("*.h")
  }
  with TemporaryDirectory() as folder:
    (Path(folder) / "main.h").write_text("#include <xdef.h>\n#define PRO_BOARD_None\n")
    return build([HERE / "buff.c", *(core / source for source in SOURCES)], [
      "-Os", "-Wall", "-Wextra", "-DFORGE_VERSION=503",
      "-DSTM32G0", "-DSTM32G0C1xx", "-DSYS_CLOCK_FREQ=64000000", "-DVRTS_TICKLESS=0",
      f"-I{folder}", *(f"-I{path}" for path in folders),
    ])

def press(mcu:STM32G0) -> tuple[int, int]:
  """Places of the next trial the button came at, and how many of them went wrong."""
  mcu.run(MS) # up to `ready`
  places, wrong = 0, 0
  for _ in mcu.places(MS):
    if mcu.primask: continue # an interrupt waits here for the next place
    places += 1
    mcu.pend(BUTTON)
    wrong += not (mcu.run(MS) and mcu.r[0])
  return places, wrong

def main() -> int:
  """Results of one Core, `1` when a trial goes wrong."""
  p = Print()
  core = Path(sys.argv[1] if len(sys.argv) > 1 else HERE.parents[1]).resolve()
  p.run(f"Buffer of {fmt_path(str(core))} in the simulator")
  mcu = STM32G0(firmware(core))
  for name in ("ready", "done"): mcu.on(name, mcu.stop)
  misses = 0
  for trial in TRIALS:
    places, wrong = press(mcu)
    good = places and not wrong
    (p.inf if good else p.err)(f"Button at {places} places of a {trial}, {wrong} went wrong")
    misses += not good
  if misses: p.err(f"{fmt_count(misses, 'trial')} failed")
  else: p.ok("Every trial passed")
  return min(misses, 1)

if __name__ == "__main__":
  sys.exit(main())
