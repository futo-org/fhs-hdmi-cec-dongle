# Compliance documents

| File | What |
|---|---|
| `TEST-PLAN.typ` | Device, setup, operating mode, tests and pass criteria |
| `TEST-GUIDE.typ` | Operator steps for the test laboratory |
| `BLOCK-DIAGRAM.typ` | Block diagram |
| `setup-laptop.sh` | Prepares the Ubuntu laptop that ships with the samples |

The `compliance` job in `hardware.yml` builds the PDF files, the schematic and the BOM. To build one
document, run this command in `hardware/pcb`:

    mise x typst@0.15.1 -- typst compile --root ../.. compliance/TEST-PLAN.typ

## Prepare the laptop

1. Install Ubuntu 26.04 on an amd64 laptop. Select automatic login.
2. Do not install the `fhs-cec` driver. It holds the USB interface that the test page uses.
3. Run `./setup-laptop.sh` as the desktop user.
4. Restart the laptop while it is online. Chrome opens the test page and stores it for offline use.
5. Set airplane mode to on, and restart again. Make sure that the page opens.
6. Do all steps in the test guide with the TV and each dongle. Let the page run for a minimum of 4 hours.
