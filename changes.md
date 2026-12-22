# Changes

Release history of **OpenCPLC Core**, newest first.

## `0.7.3` Buffer

- `heap_new` keeps no list, 104B of heap back per thread
- Fix: byte received during `UART_Clear` stopping reception
- Fix: packet received during read of a full buffer overwriting messages waiting in it
- Fix: USB CDC losing line coding host sets while device is busy

## `0.7.2` Idle

- `PWR_IdleTicks` sleeps without tick, timed by LSE crystal
- UART `fifo` holds bytes while interrupts are off
- Numbers print up to 4× faster on Cortex-M0+
- EEPROM skips a value it holds, cyclic writes wear no flash
- Fix: idle holding interrupts off, tickless clock jumps, late delays
- Fix: torn UART message count making Modbus drop a request
- Fix: EEPROM losing a key to one aged bit after a rewrite
- Fix: ADC start-up waiting several times too long, wake from Stop included

## `0.7.1` Timers

- `TIM_SlaveMode` starts timers together from one trigger

## `0.7.0` STM32G474

- **STM32G474** joins G0 and WB, USB and sleep included
- UART wakes core from Stop, `VRTS_TICKLESS` idles without tick
- API names unified, `CAP_t` one per timer: old code fails to build
- Fix: I2C without internal pull-up driving its lines high

## `0.6.6` Encryption

- `BLD_Cipher` decrypts update image from `make dist CIPHER=`
- `BLD_CipherId` gives key fingerprint Forge shows
- `make lint` passes new `switch` and `status_t` checks
- `RTC_Reset` returns status, `PDB_IterInit` nothing
- Host RTC runs as chip: from 2000-01-01, `RtcReady` once set
- Fix: Modbus master waiting out refused send, stale MAX31865 reading
- Fix: EEPROM and PDB touching flash after refused init, I-Am lost behind own frame

## `0.6.5` Lint

- `make lint` of Forge 0.5.3 passes, new `ary_*_static`, `QUEUE_NewStatic` and `MBB_InitStatic`
- **CAP** edge capture with filter, `PWM_GetPosition`
- Panic works in interrupt and full console, hard fault gives faulting address
- Fix: stuck UART, I2C after NACK, short PWMI periods, masked EXTI firing
- Fix: heap misuse in Modbus master and I2C, `str_to_uf32` overflow, `MBB_Init` with more than two arguments

## `0.6.4` Clocks

- Fixed VRTS tick up to 20% fast
- Fixed clock switch from `RCC_2MHz` on STM32G0 and STM32WB
- Fixed relay release delayed by `DOUT_RELAY_STUN_ms`
- Fixed `UART_ReInit` stalling after a finished send
- Fixed `timeout` failing a wait met while another thread held the processor

## `0.6.3` BACnet + PIN

- **BACnet** MS/TP server and client on RS485
- **BLE** pairing with PIN and encrypted link, `BLE_PIN_ENABLE`
- BLE retries advertising after a refusal

## `0.6.2` One bootloader

- **Bootloader** built by Forge with each image, from its `boot.h`
- Keys, power hold and board variant in `boot.h`
- **BLD** driver in place of `boot`, settings stay `BOOT_`
- Folders renamed to `drv/`, `bin/` and `plc/io/`
- Projects need Forge 0.5.1

## `0.6.1` PDB + M24x

- **PDB** format `1` with page headers, older bases read as none
- EEPROM only by key, values saved by address read as none
- **JRN** record with event data
- **M24x** driver, I2C master on host

## `0.6.0` Tests

- **Tests** on computer with `make test`, chip flash modeled in `hal/host`
- **EEPROM** and **PDB** survive power cuts, moved to `lib/sys`
- `FLASH_Save` records of older Core read as none

## `0.5.6` Bootloader

- **Bootloader** `key` variant starts only Ed25519-signed images
- Projects need Forge 0.4.8, standard library moved to `lib/std`

## `0.5.5` ADC

- ADC errata in driver, buffers sized by `adc_record_scan_max`
- LSE starts at medium-high drive, `RTC_LSE_DRIVE`
- Image header with chip and epoch, room for signature

## `0.5.4` Log

- Log levels gate at compile time, `LOG_LEVEL_NIL` silences the log
- UART presets for every standard baud

## `0.5.3` Flash

- Fixed `FLASH_WritePage` on a blank page, bootloaders rebuilt
- `FLASH_WritePage` in double words on STM32WB, bootloaders rebuilt

## `0.5.2` RTC

- Fixed RTC time set, `RTC_SetDatetime` reports a refused write

## `0.5.1` BLE

- **BLE** advertises the service UUID
- Fixed Modbus slave coil writes
- CPU2 stack reinstalled on every run
- `TASK_Add` reports a refused task

## `0.5.0` USB

- **USB** device stack with a CDC virtual COM port on STM32G0 and STM32WB
- **BLE** and WPAN radio on STM32WB, with CPU2 firmware and a flashing script
- **Bootloader** with a staging slot and CRC-checked images
- Board layer `brd` and drivers `dvr` moved to the top level
- New drivers: ISM330, GNSS, SHT4x and RGB

## `0.4.3` Host

- Minimal HAL wrappers for the host backend
- Device drivers moved to `plc/dvr`

## `0.4.2` Flash

- Fixed STM32 flash verification

## `0.4.1` Fixes

- Fixed host CRC, cooperative VRTS and RTC alarms
- Fixed heap alignment, PDB iteration and buffer overflow recovery
- Fixed Modbus writes, TWI validation, UART parity and PWM frequency

## `0.4.0` I/O

- New GPIF/DIN input filtering, better AIN/ADC sampling, runtime PWM control
- EEPROM and PDB on emulated NOR flash in the host
- Fixes across RTC, I2C, Modbus, LPUART, ADC, flash, heap and 1-Wire

## `0.3.2` BOR

- Added brown-out reset _(BOR)_ support
- RTC keeps time across resets; backup domain resets only on power-on

## `0.3.1` Refactor

- Project-wide refactor of style and paths

## `0.3.0` Shell

- Refactored shell and `cmd` layer
- Added picoDB `pdb` as lightweight local storage
- Added RTC-based CRON scheduler

## `0.2.1` IWDG

- Fixed **IWDG** register and function naming
- Improved readme readability

## `0.2.0` Rewrite

- Full rewrite around a multiplatform, multi-family directory structure
- Targets **STM32G0** and **STM32WB**, building on Windows and Linux
