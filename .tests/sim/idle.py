# .tests/sim/idle.py

"""
Idle of Core in the simulator `mcusim`, on STM32G0 at 64MHz with a 32768Hz crystal.

A button interrupts every instruction in turn, so each race of the idle gets tried:
the handler has to run before a byte at 921600 ends, and the thread it wakes soon after.
Then a second passes under presses at random, with HSI16 off by 1%:
each `delay` ends at its tick, the ticker keeps to the crystal, and the core sleeps in between.
Last, sleeps without the tick start at each cycle just before its edge, and no tick gets lost.

  py opencplc/develop/.tests/sim/idle.py [CORE]

`C:/Python/mcusim` has to be on `PYTHONPATH`. `CORE` is the Core to try, this one by default.
"""

import sys, random
from math import inf
from pathlib import Path
from tempfile import TemporaryDirectory
from typing import Iterator
from mcusim import build, Image, STM32G0, IRQ0, SYSTICK, US, MS, SECOND
from xaeian import Print, fmt_count, fmt_path

HERE = Path(__file__).resolve().parent
SOURCES = (
  "hal/stm32/sys/vrts.c", "hal/stm32/sys/vrts_pendsv.s", "hal/stm32/sys/pwr.c",
  "hal/stm32/per/adc.c", "hal/stm32g0/per/adc_g0.c", "hal/stm32g0/sys/pwr_g0.c",
  "hal/stm32g0/sys/irq_g0.c", "hal/stm32g0/sys/startup.c", "hal/stm32g0/inc/system_stm32g0xx.c",
)
# Settings of the firmware: idle with the tick, tickless in Sleep and in Stop, `PWR_Idle` alone
MODES = {
  "tick": "-DVRTS_TICKLESS=0 -DIDLE_STOP=0 -DIDLE_LOOP=0",
  "sleep": "-DVRTS_TICKLESS=1 -DIDLE_STOP=0 -DIDLE_LOOP=0",
  "stop": "-DVRTS_TICKLESS=1 -DIDLE_STOP=1 -DIDLE_LOOP=0",
  "loop": "-DVRTS_TICKLESS=0 -DIDLE_STOP=0 -DIDLE_LOOP=1",
}
# Both ends of what ARM leaves open, and a board without a crystal
CHIPS = {"early": {}, "late": {"late": True}, "without LSE": {"lse": False}}
BUTTON = IRQ0 + 5 # EXTI0

def firmware(core:Path, mode:str) -> Image:
  """`idle.c` on a Core."""
  folders = {
    header.parent for part in ("hal/arm", "hal/stm32", "hal/stm32g0", "lib")
    for header in (core / part).rglob("*.h")
  }
  with TemporaryDirectory() as folder:
    (Path(folder) / "main.h").write_text("#include <xdef.h>\n#define PRO_BOARD_None\n")
    return build([HERE / "idle.c", *(core / source for source in SOURCES)], [
      "-Os", "-Wall", "-Wextra", "-DFORGE_VERSION=503",
      "-DSTM32G0", "-DSTM32G0C1xx", "-DSYS_CLOCK_FREQ=64000000", *MODES[mode].split(),
      f"-I{folder}", *(f"-I{path}" for path in folders),
    ])

def drift(mcu:STM32G0) -> float:
  """Ticker against the time [µs], always `0` in a program without a tick."""
  if not mcu.systick.on: return 0
  ticks = mcu.word("VrtsTicker", 8) + (mcu.pending >> SYSTICK & 1)
  return 1000 * (ticks - mcu.systick.value() / (mcu.systick.load + 1)) - mcu.now / US

def spread(values:list[float]) -> float:
  """Distance between the extremes, without end when the core slept for good."""
  return max(values) - min(values) if values else inf

def race(mcu:STM32G0) -> tuple[float, float, float]:
  """Press at every instruction of 20ms: longest wait for handler and thread, stray ticker [µs]."""
  handler, thread, drifts = [], [], []
  def served() -> None:
    handler.append(mcu.now - start)
    drifts.append(drift(mcu))
  mcu.run(50 * MS)
  mcu.on("button_irq", served)
  mcu.on("button_answer", mcu.stop)
  for _ in mcu.places(20 * MS):
    start = mcu.now
    mcu.pend(BUTTON)
    mcu.run(20 * MS)
    thread.append(mcu.now - start)
  return max(handler, default=inf) / US, max(thread) / US, spread(drifts)

def second(mcu:STM32G0) -> tuple[int, int, float, float]:
  """Press at random: delays, the wrong ones, stray ticker [µs], time asleep [%]."""
  wrong, drifts = [], []
  def press() -> None:
    mcu.pend(BUTTON)
    mcu.at(mcu.now + draw.randint(1000, 10_000) * US, press)
  draw = random.Random(1)
  mcu.run(50 * MS)
  mcu.on("delay_over", lambda: wrong.append(mcu.r[0]))
  mcu.on("button_irq", lambda: drifts.append(drift(mcu)))
  press()
  slept = mcu.slept
  mcu.run(SECOND)
  asleep = 100 * (mcu.slept - slept) / SECOND
  return len(wrong), sum(wrong), spread(drifts), asleep

def edges(mcu:STM32G0) -> float:
  """Sleeps from each of the last cycles before an edge of the tick: largest stray [µs]."""
  draw = random.Random(1)
  mcu.run(50 * MS)
  mcu.on("PWR_IdleTicks", mcu.stop)
  tick = mcu.systick
  for _ in range(1000): # a sleep of 2 ticks or more, a third of a tick before the edge at most
    if mcu.run(MS) and mcu.r[0] >= 2 and tick.value() < tick.load / 3: break
    mcu.at(mcu.now + draw.randint(100, 900) * US, mcu.pend, BUTTON)
  else: return inf
  start, before = mcu.save(), drift(mcu)
  strays = []
  for ahead in range(1, 200): # the edge moved, as a core clock a bit off would move it
    mcu.restore(start)
    tick.zero, tick.top = mcu.cycles + ahead, tick.load
    strays.append(abs(drift(mcu) - before) if mcu.run(20 * MS) else inf)
  return max(strays)

def checks(core:Path) -> Iterator[tuple[bool, str]]:
  """Every trial of a Core: whether it passes, and what it gave."""
  for mode in MODES:
    image = firmware(core, mode)
    limit_us = 30 if mode == "stop" else 10.8 # out of Stop the PLL has to lock first
    for chip, options in CHIPS.items():
      handler, thread, stray = race(STM32G0(image, **options))
      yield (handler < limit_us and thread < 150 and stray < 250,
        f"Press in {mode}, {chip}: handler in {handler:.1f}µs, thread in {thread:.1f}µs, "
        f"ticker strays {stray:.0f}µs")
    for hsi_Hz in 15_840_000, 16_160_000:
      delays, wrong, stray, asleep = second(STM32G0(image, hsi_Hz=hsi_Hz, late=True))
      # The tick alone keeps the time of HSI16
      yield (not wrong and asleep > 90 and (stray < 250 or mode == "tick"),
        f"Second in {mode}, HSI16 at {hsi_Hz / 1e6}MHz: {wrong} of {delays} delays wrong, "
        f"ticker strays {stray:.0f}µs, asleep {asleep:.1f}%")
    if mode in ("sleep", "stop"):
      stray = edges(STM32G0(image))
      yield (stray < 31, # a count of LSE is 30.5µs
        f"Tick edge in {mode}: sleeps 1 to 199 cycles before it, ticker strays {stray:.0f}µs")

def main() -> int:
  """Results of one Core, `1` when a check fails."""
  p = Print()
  core = Path(sys.argv[1] if len(sys.argv) > 1 else HERE.parents[1]).resolve()
  p.run(f"Idle of {fmt_path(str(core))} in the simulator")
  misses = 0
  for good, text in checks(core):
    (p.inf if good else p.err)(text)
    misses += not good
  if misses: p.err(f"{fmt_count(misses, 'check')} failed")
  else: p.ok("Every check passed")
  return min(misses, 1)

if __name__ == "__main__":
  sys.exit(main())
