#!/usr/bin/env python3
"""Fill in the application header and build the flash images.

Writes the image size and CRC-32 into the application's header
(app_image_header_t in Inc/boot_image.h), in both the ELF and the binary, then
writes:

    fhs-cec-app.bin    the application, what DFU updates write
    fhs-cec-full.bin   bootloader and application from the start of flash
    fhs-cec-full.hex   the same, for SWD programmers

    image.py [--require-rollback] OBJCOPY NM BOOTLOADER_ELF APP_ELF OUT_DIR

With --require-rollback the application must fit the backup slot, so the
bootloader can keep a copy of it to roll back to.
"""

import argparse
import os
import struct
import subprocess
import tempfile
import zlib

HEADER = struct.Struct("<III")
HEADER_SIZE_OFFSET = 4
HEADER_CRC_OFFSET = 8
WORD = 4
ERASED = b"\xff"


def symbol(nm, elf, name):
    out = subprocess.run([nm, elf], check=True, capture_output=True, text=True).stdout
    for line in out.splitlines():
        fields = line.split()
        if len(fields) == 3 and fields[2] == name:
            return int(fields[0], 16)
    raise SystemExit("{}: no symbol {}".format(elf, name))


def binary(objcopy, elf):
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "image.bin")
        subprocess.run([objcopy, "-O", "binary", elf, path], check=True)
        with open(path, "rb") as f:
            return f.read()


def pad(data, multiple):
    return data + ERASED * (-len(data) % multiple)


def seal(image, header_offset):
    image = bytearray(pad(image, WORD))
    magic, _, _ = HEADER.unpack_from(image, header_offset)
    struct.pack_into("<I", image, header_offset + HEADER_SIZE_OFFSET, len(image))
    crc_at = header_offset + HEADER_CRC_OFFSET
    crc = zlib.crc32(bytes(image[:crc_at]) + bytes(image[crc_at + WORD:]))
    struct.pack_into("<I", image, crc_at, crc)
    return bytes(image), HEADER.pack(magic, len(image), crc)


def update_elf_header(objcopy, elf, header):
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "header.bin")
        with open(path, "wb") as f:
            f.write(header)
        subprocess.run([objcopy, "--update-section", ".app_header=" + path, elf], check=True)


def write(path, data):
    with open(path, "wb") as f:
        f.write(data)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("objcopy")
    parser.add_argument("nm")
    parser.add_argument("bootloader_elf")
    parser.add_argument("app_elf")
    parser.add_argument("out_dir")
    parser.add_argument("--require-rollback", action="store_true")
    args = parser.parse_args()

    app_start = symbol(args.nm, args.app_elf, "_app_start")
    header_offset = symbol(args.nm, args.app_elf, "_app_header") - app_start
    app, header = seal(binary(args.objcopy, args.app_elf), header_offset)
    backup_space = symbol(args.nm, args.app_elf, "_backup_end") - symbol(args.nm, args.app_elf, "_backup_start")
    if args.require_rollback and len(app) > backup_space:
        raise SystemExit("application is {} bytes, {} fit the backup slot".format(len(app), backup_space))
    update_elf_header(args.objcopy, args.app_elf, header)

    boot_start = symbol(args.nm, args.bootloader_elf, "g_pfnVectors")
    bootloader = binary(args.objcopy, args.bootloader_elf)
    bootloader_space = app_start - boot_start
    if len(bootloader) > bootloader_space:
        raise SystemExit("bootloader is {} bytes, {} fit".format(len(bootloader), bootloader_space))
    full = bootloader + ERASED * (bootloader_space - len(bootloader)) + app

    os.makedirs(args.out_dir, exist_ok=True)
    write(os.path.join(args.out_dir, "fhs-cec-app.bin"), app)
    full_bin = os.path.join(args.out_dir, "fhs-cec-full.bin")
    write(full_bin, full)
    subprocess.run([args.objcopy, "-I", "binary", "-O", "ihex", "--change-addresses",
                    hex(boot_start), full_bin, os.path.join(args.out_dir, "fhs-cec-full.hex")],
                   check=True)
    print("bootloader {} of {} bytes, application {} bytes, CRC {:08x}".format(
        len(bootloader), bootloader_space, len(app), HEADER.unpack(header)[2]))


if __name__ == "__main__":
    main()
