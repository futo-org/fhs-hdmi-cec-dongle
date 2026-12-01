# FHS CEC Dongle

The source repository for the FHS CEC Dongle. It gives Linux machines without CEC hardware an HDMI-CEC adapter: plug it in and the `fhs-cec` driver exposes it as `/dev/cecN` through the kernel's CEC framework.

| Path | What |
|---|---|
| `firmware/` | STM32F072 firmware |
| `driver/` | Linux kernel driver, DKMS package |
| `hardware/` | PCB and case |

## Releases

[release-please](https://github.com/googleapis/release-please) runs three release trains from conventional commits on `master`, each with its own release PR and tag:

| Train | Path | Tag | Assets |
|---|---|---|---|
| hardware | `hardware/` | `hardware-vX.Y.Z` | PCB and panel production files, STEP, case, programming package, compliance docs (schematic and block diagram PDFs) |
| firmware | `firmware/` | `firmware-vX.Y.Z` | `fhs-cec-firmware.hex`, `fhs-cec-firmware.bin` (bootloader and application, for SWD), `fhs-cec-firmware-app.bin` (application, for USB DFU), `fhs-cec-firmware-vX.Y.Z.cab` (fwupd cabinet) |
| driver | `driver/` | `driver-vX.Y.Z` | `fhs-cec-driver-vX.Y.Z.tar.gz` DKMS tarball, unpacking to `fhs-cec-X.Y.Z/` |

Each release starts as a draft and is published once its assets are attached. If an asset job fails, run the release-please workflow by hand with the draft's tag to rebuild, attach and publish it. Delete any asset the failed run already attached first: uploads never replace an existing asset.

The workflow opens release PRs with `GITHUB_TOKEN`, so **Allow GitHub Actions to create and approve pull requests** must be on under Settings → Actions → General.

## License

- Everything not listed below: [Source First License 1.1](LICENSE)
- `driver/`: [GPL-2.0](driver/LICENSE), except `fhs-cec-proto.h` (GPL-2.0 OR MIT, shared with the firmware)
- Third-party code (`firmware/Drivers/`, `firmware/ref/`): its own license
