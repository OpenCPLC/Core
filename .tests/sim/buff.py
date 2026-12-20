# .tests/sim/buff.py

"""
Message count of a buffer in the simulator `mcusim`, on STM32G0 at 64MHz.

The main loop counts messages of a buffer and the button interrupt closes one more
at every instruction of the loop in turn, the index of messages one short of its wrap:
no count may come out above `BUFF_MSG_LIMIT`.

  py opencplc/develop/.tests/sim/buff.py [CORE]

`C:/Python/mcusim` has to be on `PYTHONPATH`. `CORE` is the Core to try, this one by default.
"""

import sys
from pathlib import Path
from tempfile import TemporaryDirectory
from mcusim import build, Image, STM32G0, IRQ0, US
from xaeian import Print, fmt_path

HERE = Path(__file__).resolve().parent
SOURCES = (
  "lib/col/buff.c", "hal/stm32/sys/pwr.c", "hal/stm32g0/sys/pwr_g0.c",
  "hal/stm32g0/sys/irq_g0.c", "hal/stm32g0/sys/startup.c", "hal/stm32g0/inc/system_stm32g0xx.c",
)
LIMIT = 32 # `BUFF_MSG_LIMIT` by default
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

def counts(mcu:STM32G0) -> tuple[int, int]:
  """Places of the loop where a message closed at the wrap of its index, largest count seen."""
  seen, closed = [], []
  mcu.on("count_seen", lambda: seen.append(mcu.r[0]))
  mcu.on("button_irq", lambda: closed.append(mcu.now))
  # The loop keeps one message, so each press the handler takes moves the index by one
  for _ in range(4 * LIMIT):
    if len(closed) == LIMIT - 1: break
    mcu.pend(BUTTON)
    mcu.run(20 * US)
  else: return 0, 0
  seen.clear()
  places = 0
  for _ in mcu.places(5 * US):
    places += 1
    mcu.pend(BUTTON)
    mcu.run(20 * US)
  return places, max(seen, default=0)

def main() -> int:
  """Result of one Core, `1` when a count comes out too large."""
  p = Print()
  core = Path(sys.argv[1] if len(sys.argv) > 1 else HERE.parents[1]).resolve()
  p.run(f"Message count of {fmt_path(str(core))} in the simulator")
  places, most = counts(STM32G0(firmware(core)))
  text = f"Message closed at {places} places of the loop, largest count {most} of {LIMIT}"
  if places and most <= LIMIT:
    p.ok(text)
    return 0
  p.err(text)
  return 1

if __name__ == "__main__":
  sys.exit(main())
