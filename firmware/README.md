# fhs-hdmi-cec firmware

Firmware for the FHS CEC dongle (`hardware/pcb`, STM32F072CBU6, Cortex-M0). STM32Cube HAL and
TinyUSB, both vendored in `Drivers/`.

The dongle is a USB HDMI-CEC adapter for the Linux kernel's CEC framework. The `fhs-cec` driver
(`../driver`) enables it, sets its logical addresses and sends frames; the firmware moves frames
between the bus and USB and reports the result of every transmit. It does nothing on the bus
until the driver enables it. The kernel and userspace own all CEC policy: address allocation,
replies, routing, retries.

The wire protocol is `../driver/fhs-cec-proto.h`, included by both sides.

## Quick start

    mise install            # one-time: fetch the pinned toolchain
    mise run build          # configure + build (Debug preset)
    mise run load           # build, flash bootloader + application over SWD, reset
    mise run flash          # build, flash over USB DFU
    mise run monitor        # debug console over USB (Debug builds only)
    mise tasks              # full list

`PRESET=Release mise run load` for the Release preset. Artifacts land in `build/<preset>/`:

| File | What |
|---|---|
| `fhs-hdmi-controller.elf`, `.map` | the application |
| `fhs-cec-bootloader.elf`, `.map` | the bootloader |
| `fhs-cec-app.bin` | the application, what USB DFU and fwupd write |
| `fhs-cec-full.bin`, `.hex` | bootloader and application from `0x08000000`, for SWD and the ROM bootloader |

## Bootloader and flashing

Flash holds a USB DFU bootloader, the application, a backup of the last good application, the
boot state page and the settings page (`layout.ld`):

| Region | Address | Size |
|---|---|---|
| Bootloader | `0x08000000` | 12 KiB |
| Application | `0x08003000` | 56 KiB |
| Backup | `0x08011000` | 56 KiB |
| Boot state | `0x0801F000` | 2 KiB |
| Settings | `0x0801F800` | 2 KiB |

The bootloader (`bootloader/`) checks the application's header: a magic, the image size and a
CRC-32 that `tools/image.py` writes after linking. It starts a valid image under the independent
watchdog (about 13 s), which the application keeps fed. An image that has run with USB
configured for 5 s writes a confirm record, keyed by its CRC, to the boot state page.

| At reset | The bootloader |
|---|---|
| The application asked for DFU | copies a confirmed application to the backup slot, then stays in DFU mode until the host is idle for 30 s |
| Confirmed image | starts it |
| Unconfirmed image | starts it as a trial |
| A trial hung (watchdog), reset itself 3 times, or ran 60 s without USB | restores the backup |
| An interrupted write left no valid image | restores the backup |
| A confirmed image hung | stays in DFU mode for 30 s, then starts it again |
| Nothing to start or restore | stays in DFU mode |

In DFU mode the dongle is `3a4c:4663` with `bcdDevice` `0x0000`. After a rollback it reports
the old version again, so fwupd offers the same update; a second release fixes a bad one. The
bootloader is never updated over USB: only SWD or the `DFU` jumper (BOOT0, the STM32 ROM
bootloader) replace it.

Release images must fit the backup slot; `tools/image.py` fails the build otherwise. Debug
images are larger and fill both slots, so they run without rollback.

The application links at `0x08003000`. The Cortex-M0 has no vector table offset register, so it
copies its vectors to the start of RAM and maps RAM at address 0 before anything else runs.

`mise run flash` needs no probe and no jumper. It sends the standard DFU `DETACH` request to the
running firmware, then flashes whichever bootloader appears:

- **The FHS bootloader**: `dfu-util` writes `fhs-cec-app.bin`, then the task detaches back to
  the application.
- **The STM32 ROM bootloader**: firmware 0.1.0 predates the FHS bootloader and detaches
  into the ROM, as does a dongle with the `DFU` jumper bridged. `dfu-util` writes
  `fhs-cec-full.bin` from `0x08000000`. Firmware 0.1.0 has no DFU runtime interface, so for a
  dongle reporting that version (USB `bcdDevice` `0x0010`) the task sends the old `ENTER_DFU`
  vendor request instead.

A blank chip has no firmware to answer, so it needs the jumper or SWD (`SWDIO`/`SWCLK`/`NRST`
test points, an ST-LINK and `probe-rs`, chip `STM32F072CB`).

fwupd's dfu plugin updates the application through the same bootloader. It needs this quirk,
which also gives a dongle left in DFU mode version 0.0.0 so fwupd offers it an update:

    [USB\VID_3A4C&PID_4663]
    Plugin = dfu
    VersionFormat = triplet
    Flags = detach-for-attach,add-instance-id-rev

    [USB\VID_3A4C&PID_4663&REV_0000]
    Version = 0.0.0

Each firmware release carries `fhs-cec-firmware-vX.Y.Z.cab`, the cabinet fwupd installs: a DFU
file of `fhs-cec-app.bin` with `bcdDevice` as its release, and its metainfo.
`tools/build-cab.sh` builds it, in CI and by hand. It needs fwupdtool 2.x, so on macOS run it in
Fedora:

    docker run --rm -v "$PWD:/fw" -w /fw fedora:latest bash -c \
      'dnf -y -q install fwupd && tools/build-cab.sh build/Release/fhs-cec-app.bin 0.2.0 fhs-cec-firmware-v0.2.0.cab'

The version must match `Inc/version.h`, which release-please bumps with each firmware release.

On Linux the ST-LINK needs the udev rule once:

    sudo cp tools/49-stlink.rules /etc/udev/rules.d/
    sudo udevadm control --reload && sudo udevadm trigger

## Presets

| Preset | `FHS_CEC_DEBUG_SHELL` | USB interfaces | Size |
|---|---|---|---|
| Debug (`-O0`) | ON | CEC adapter + CDC-ACM debug console | ~108 KiB, no rollback |
| Release (`-Os`) | OFF | CEC adapter only | ~19 KiB |

The driver binds the CEC interface in both. Release compiles out the console, frame decoder,
line diagnostics and fault injection.

`FHS_CEC_EDID` (default ON) builds the DDC EDID reader. Turn it off for boards without DDC wired
to the MCU: `EDID=OFF mise run build`. The driver then falls back to the stored address.

## Layout

| Path | What |
|---|---|
| `Src/main.c` | wiring only |
| `bootloader/` | the USB DFU bootloader: image check, boot decision, backup and restore, watchdog, DFU descriptors |
| `layout.ld` | flash and RAM regions shared by both linker scripts |
| `Inc/boot_image.h` | the image header, confirm record and DFU request the bootloader and application share |
| `Src/boot_state.c` | confirm records in the boot state page, shared with the bootloader |
| `Src/boot_health.c` | the application's side of rollback: feeds the watchdog, confirms the image |
| `Src/bootloader.c` | the application's side: image header, vector relocation, DFU request |
| `Inc/board.h` | pin map |
| `Src/cec.c` | CEC peripheral, ISR, transmit/receive, receiver watchdogs |
| `Src/adapter.c` | the driver protocol: vendor requests in, events out, fault injection |
| `Src/usb.c` | TinyUSB glue, descriptors, CEC interface class driver, CDC stdio |
| `Src/settings.c` | physical address persisted in the last flash page |
| `Src/system_clock.c` | 48 MHz from HSI48, CRS trimmed against USB SOF |
| `Src/led.c` | status LED |
| `Src/cec_log.c`, `shell.c`, `console.c`, `cec_diag.c` | debug console only |
| `Inc/tusb_config.h` | TinyUSB options |
| `Drivers/` | CMSIS, STM32F0xx HAL, TinyUSB 0.21.0 (device core, CDC, DFU, FSDEV port) |
| `cmake/` | generated build config. Only `files.cmake` is yours to edit |
| `tools/` | ST-LINK udev rule, `monitor.py`, `flash.py` (USB DFU), `image.py` (image header and full image), `build-cab.sh` (fwupd cabinet) |
| `docs/` | ST PDFs + `.txt` pdftotext dumps (grep these) |
| `ref/` | reference CEC code, not compiled |

## Hardware

| Net | MCU | Notes |
|---|---|---|
| CEC_MCU | PB8, AF0 | through 100R and Q1 to HDMI pin 13, open drain, internal pull-up. Q1 cuts the pin off the bus when unpowered |
| USB_DM / USB_DP | PA11 / PA12 | USB-C, internal D+ pull-up |
| LED_DRV | PB13 | active high. On while the driver has the adapter enabled |
| HPD_MCU | PA0 | HDMI HPD through U5 Schmitt buffer, unused by firmware |
| UART_TX / UART_RX | PA2 / PA3 | test points, unused by firmware |
| DDC_SCL_MCU / DDC_SDA_MCU | PB6 / PB7 | EDID (`FHS_CEC_EDID`) |
| BOOT0 | | `DFU` jumper |

HDMI 5V is not wired to the MCU on this revision.

No crystal. SYSCLK and the USB clock are HSI48; CRS trims it against the host's 1 kHz SOF. HSI
(8 MHz) stays on for the CEC kernel clock, HSI/244 = 32.787 kHz.

## Behaviour

- **Idle until enabled.** Ack mask empty, nothing forwarded. USB reset or `SET_ENABLE 0` returns to idle.
- **One result per transmit, always.** Every accepted frame produces exactly one `EV_TX_DONE`
  within 1 s (`CEC_TX_TIMEOUT_MS`), checked against `FHS_CEC_TX_BUDGET_MS` at compile time. The
  kernel core gives up after 2.1 s, and on current kernels one timeout during address claiming
  leaves the adapter unconfigured. A wedged transmit is re-initialised and reported as `ARB_LOST`
  (if arbitration was lost) or `ERROR`.
- **One attempt per frame.** The kernel core retries NACKs. Arbitration retries are the
  hardware's own.
- **A new `TRANSMIT` abandons the old one** without a result. The driver drops stale results by
  sequence number.
- **Signal free time is the hardware's.** The STM32 applies the spec values (3/5/7 bit periods)
  itself; the kernel's value is ignored.
- **Receive filter in software.** Full listening mode always (reduced mode wedges, see below).
  Forwarded: broadcast, frames to an acked address, everything with monitor-all.
- **Physical address** is stored in flash (`SET_PHYS_ADDR`), default `1.0.0.0`. The driver reads
  it at probe, after trying the display's EDID (`GET_EDID`).
- **EDID** is read over DDC on request, one block per `GET_EDID`. The read blocks the main loop
  for ~240 ms, so the driver only asks at probe.

## Debug console

Debug builds only. CDC-ACM on the same USB cable, `mise run monitor`. The banner prints when a
terminal opens the port.

```
cec send <dest> [hex...]  one frame, from the host's address, else from 15. No payload = poll
cec listen <own|all>      print frames to us + broadcasts (default), or every frame
cec raw <on|off>          raw wire bytes before each frame (default on)
cec tol <std|ext>         rx timing tolerance
cec reset                 re-init the peripheral
cec dump                  registers, counters, last 32 ISR events
fault <none|nack|late|drop|wedge>   break the next host exchange, one shot
diag line|noise|trace|txtrace|hold  line instrumentation, peripheral suspended
status                    firmware, USB, adapter, ack mask, stored address, counters
```

Every frame, both directions, from the host or the console:

```
[  15.453] RX [04 83]
              TV    -> us     83                 Give Physical Address
[  15.592] TX [4f 84 10 00 04]  ok
              us    -> all    84 10 00 04        Report Physical Address 1.0.0.0 Playback
```

`us` is any address in the ack mask. Results: `ok`, `NO ACK`, `REJECTED by a follower`
(broadcast), `ARBITRATION LOST`, `FAILED, collision on the line`, `FAILED`. A tag in brackets
marks frames that did not come from the host (`local`, `fault`).

A local `cec send` abandons a host frame in flight. Bench only.

`fault` exercises the driver's error paths against the real kernel core:

| fault | effect | driver should |
|---|---|---|
| `nack` | next host frame reports NACK, never sent | let the core retry |
| `late` | next host result arrives after 2.5 s | core times out; driver drops the late result by seq |
| `drop` | next received frame not forwarded | nothing |
| `wedge` | next host result never sent | core times out, next transmit works |

`diag txtrace` settles "is anyone acking us": it samples the pin while the peripheral drives it.
Start bit 3700 us low, a 0 is 1500 us low, a 1 is 600 us, bit period 2400 us:

```
  low    3691 us  start bit
  low    1494 us  data 0        header 0x40 = initiator 4, destination 0
  low    1513 us  data 0        <- ack: TV holding the line past our 610 us
```

`diag noise` on a quiet bus wants `0 edges, 100% high`; thousands of edges means the line is
floating. `diag line` wants `pull-up present` and `while driving: pin reads low`.

## Peripheral quirks (all reproduced, all worked around in `cec.c`)

1. **Reduced listen mode goes deaf.** LSTN=0 with TV and soundbar traffic: after a TV power
   transition the receiver delivers nothing, no flag, registers normal, until re-init. Full
   listening always, address filter in software.
2. **RXOVR is not an overrun.** It fired for someone else's unacked directed frame (TV polling a
   sleeping soundbar). In full mode the same event is RXACKE. Counted as foreign nack, silent.
3. **HAL `__HAL_CEC_CLEAR_FLAG` is `ISR |= bit`**: read-modify-write acks flags raised in
   between. Own ISR, plain `ISR = bit` stores.
4. **HAL `HAL_CEC_SetDeviceAddress` ORs the new address into CFGR** without clearing the old one.
   `cec_set_ack_mask` writes the OAR field itself.
5. **CECEN=0 aborts rx/tx; ISR flags survive.** Every disable/enable path re-arms, and a frame it
   aborted reports `ERROR`.
6. Back-to-back CECEN toggles in the ISR do nothing (32 kHz domain). Re-init is `HAL_CEC_Init`
   from the main loop.

Safety nets in `cec_task()`:

| Net | Trigger | Action |
|---|---|---|
| tx timeout | transmit pending > 1 s | re-init, result `ARB_LOST` or `ERROR` |
| reply watchdog | our directed query (8f 8c 83 46 9f 91) acked, no frame at all in 1.5 s | re-init |
| rx stuck | ≥4 overruns and no frame for 2 s | re-init |

Re-inits count as `recoveries` in `GET_STATUS` (the driver's debugfs status) and `cec dump`.

## Bus behaviour worth knowing (LG 50QNED75BA bench)

For whoever writes the userspace side:

- **HDMI pin 18 (+5V) must be driven.** TVs gate CEC per port on it: without it the TV transmits
  to you and NACKs everything you send.
- **A device that has not reported its physical address is ignored.** The TV acks its commands
  and does nothing.
- **Wait ~10 s after a power command.** The TV NACKs directed frames mid-transition; a burst of
  commands makes a working link look broken. Full LG boot is ~35 s.
- **The TV tramples the first reply after a wake**: it sends its next frame on top of our
  `<Report Physical Address>`, which reads as a rejected broadcast. Retry once after ~150 ms.
- **One Touch Play** is `<Image View On>` to the TV, then `<Active Source>` once that is acked.
- **Volume keys** go to the audio system (LA 5) while it has System Audio Mode on (it broadcasts
  `72 01` after every wake), otherwise to the TV.
- The soundbar (Samsung HW-Q600F, LA 5) is polled by the TV every second while booting and
  every 14 s while asleep.

## Chip facts

- CEC base `0x4000_7800`, APB1, `RCC_APB1ENR.CECEN` (bit 30). NVIC 30 `CEC_CAN_IRQn`, shared with CAN.
- CEC kernel clock: `RCC_CFGR3.CECSW` 0 = HSI/244, 1 = LSE.
- `CEC_CFGR` and `CEC_IER` writable only with `CECEN=0`.
- USB: NVIC 31 `USB_IRQn`, 1 KiB packet memory, internal D+ pull-up (`USB_BCDR.DPPU`).
- Flash: 128 KiB, 2 KiB pages. The last page is `SETTINGS` in `layout.ld`.

## Reference documents

| File | What |
|---|---|
| `docs/RM0091-rev10.pdf` | reference manual. §31 HDMI-CEC p.892-910, §A.13 code examples p.966 |
| `docs/DS-STM32F072.pdf` | datasheet: AF tables 14/15, memory map |
| `docs/AN4066-hdmi-cec-network-stm32f0.pdf` | ST app note: CEC on STM32F0 |
| `docs/ST-training-HDMI-CEC.pdf` | ST training slides on the CEC block |
| `docs/STSW-STM32134_cec_firmware.zip` | AN4066 firmware, unzipped in `ref/stsw-stm32134/` |
| `docs/cec-bringup-plan.md` | the original Nucleo bring-up plan |
| `docs/cec-implementation.md` | one-page map of the CEC code |
