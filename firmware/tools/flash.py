#!/usr/bin/env python3
"""Flash the dongle over USB DFU.

    flash.py detach                 reboot the running firmware into a bootloader
    flash.py write APP_BIN FULL_BIN flash whichever bootloader the dongle reaches

Firmware with the FHS bootloader detaches into it, and gets APP_BIN. Firmware
0.1.0 predates it and detaches into the STM32 ROM bootloader, as does a
dongle with the DFU jumper bridged; those get FULL_BIN, the bootloader and the
application together.
"""

import argparse
import enum
import subprocess
import sys
import time

import libusb_package
import usb.core
import usb.util

# driver/fhs-cec-proto.h
USB_VID = 0x3A4C
USB_PID = 0x4663
REQ_ENTER_DFU = 0x09

ROM_VID = 0x0483
ROM_PID = 0xDF11
FLASH_BASE = 0x08000000

# Firmware 0.1.0 packed bcdDevice as 0xJJMN. Later firmware packs it as 0xMmPP.
LAST_VENDOR_DFU_FIRMWARE = 0x0010

DFU_CLASS = 0xFE
DFU_SUBCLASS = 0x01
DFU_PROTOCOL_RUNTIME = 0x01
DFU_PROTOCOL_DFU_MODE = 0x02
DFU_DETACH = 0x00
DFU_DETACH_TIMEOUT_MS = 1000

DEVICE_WAIT_S = 10
POLL_S = 0.1
# fwupd's dfu plugin briefly claims every DFU device that appears.
DFU_UTIL_ATTEMPTS = 3
DFU_UTIL_RETRY_S = 1

VENDOR_OUT_TO_DEVICE = usb.util.CTRL_OUT | usb.util.CTRL_TYPE_VENDOR | usb.util.CTRL_RECIPIENT_DEVICE
CLASS_OUT_TO_INTERFACE = usb.util.CTRL_OUT | usb.util.CTRL_TYPE_CLASS | usb.util.CTRL_RECIPIENT_INTERFACE


class Mode(enum.Enum):
    FIRMWARE = "firmware"
    BOOTLOADER = "FHS bootloader"
    ROM = "STM32 ROM bootloader"


def firmware_version(bcd):
    if bcd <= LAST_VENDOR_DFU_FIRMWARE:
        return "{}.{}.{}".format(bcd >> 8, (bcd >> 4) & 0xF, bcd & 0xF)
    return "{}.{}.{}".format(bcd >> 12, (bcd >> 8) & 0xF, bcd & 0xFF)


def dfu_interface(dev, protocol):
    return usb.util.find_descriptor(
        dev.get_active_configuration(),
        bInterfaceClass=DFU_CLASS,
        bInterfaceSubClass=DFU_SUBCLASS,
        bInterfaceProtocol=protocol,
    )


# Any STM32 in ROM DFU mode shares 0483:df11, so the dongle's own IDs come first.
def find():
    dev = libusb_package.find(idVendor=USB_VID, idProduct=USB_PID)
    if dev is not None:
        if dfu_interface(dev, DFU_PROTOCOL_DFU_MODE) is not None:
            return Mode.BOOTLOADER, dev
        return Mode.FIRMWARE, dev
    if libusb_package.find(idVendor=ROM_VID, idProduct=ROM_PID) is not None:
        return Mode.ROM, None
    return None, None


def detach(dev):
    uses_vendor_request = dev.bcdDevice <= LAST_VENDOR_DFU_FIRMWARE
    request = "ENTER_DFU" if uses_vendor_request else "DFU_DETACH"
    target = Mode.ROM if uses_vendor_request else Mode.BOOTLOADER
    print("firmware {}: sending {}".format(firmware_version(dev.bcdDevice), request), flush=True)
    try:
        if uses_vendor_request:
            dev.ctrl_transfer(VENDOR_OUT_TO_DEVICE, REQ_ENTER_DFU)
        else:
            itf = dfu_interface(dev, DFU_PROTOCOL_RUNTIME)
            if itf is None:
                sys.exit("firmware has no DFU runtime interface: bridge the DFU jumper and replug")
            dev.ctrl_transfer(CLASS_OUT_TO_INTERFACE, DFU_DETACH, DFU_DETACH_TIMEOUT_MS,
                              itf.bInterfaceNumber)
    except usb.core.USBError as e:
        sys.exit("{} failed ({}): bridge the DFU jumper and replug".format(request, e))
    return target


def wait_for(modes):
    deadline = time.monotonic() + DEVICE_WAIT_S
    while time.monotonic() < deadline:
        try:
            mode, dev = find()
        except usb.core.USBError:
            mode = None
        if mode in modes:
            return mode, dev
        time.sleep(POLL_S)
    sys.exit("no {} appeared within {} s".format(" or ".join(m.value for m in modes), DEVICE_WAIT_S))


def leave_bootloader():
    _, dev = wait_for((Mode.BOOTLOADER,))
    itf = dfu_interface(dev, DFU_PROTOCOL_DFU_MODE)
    dev.ctrl_transfer(CLASS_OUT_TO_INTERFACE, DFU_DETACH, DFU_DETACH_TIMEOUT_MS, itf.bInterfaceNumber)
    _, dev = wait_for((Mode.FIRMWARE,))
    print("running firmware {}".format(firmware_version(dev.bcdDevice)), flush=True)


def dfu_util(args):
    for _ in range(DFU_UTIL_ATTEMPTS):
        if subprocess.run(["dfu-util"] + args).returncode == 0:
            return
        time.sleep(DFU_UTIL_RETRY_S)
    sys.exit("dfu-util failed {} times".format(DFU_UTIL_ATTEMPTS))


def reach_bootloader():
    mode, dev = find()
    if mode is None:
        sys.exit("no dongle on USB: bridge the DFU jumper and replug instead")
    if mode is Mode.FIRMWARE:
        mode, _ = wait_for((detach(dev),))
    print("in the {}".format(mode.value), flush=True)
    return mode


def write(app_bin, full_bin):
    if reach_bootloader() is Mode.BOOTLOADER:
        dfu_util(["-d", "{:04x}:{:04x}".format(USB_VID, USB_PID), "-a", "0", "-D", app_bin])
        leave_bootloader()
    else:
        dfu_util(["-d", "{:04x}:{:04x}".format(ROM_VID, ROM_PID), "-a", "0",
                  "-s", "{:#010x}:leave".format(FLASH_BASE), "-D", full_bin])
        _, dev = wait_for((Mode.FIRMWARE,))
        print("running firmware {}".format(firmware_version(dev.bcdDevice)), flush=True)


def main():
    parser = argparse.ArgumentParser()
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("detach")
    write_parser = commands.add_parser("write")
    write_parser.add_argument("app_bin")
    write_parser.add_argument("full_bin")
    args = parser.parse_args()

    if args.command == "detach":
        reach_bootloader()
    else:
        write(args.app_bin, args.full_bin)


if __name__ == "__main__":
    main()
