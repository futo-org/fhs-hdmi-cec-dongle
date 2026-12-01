#!/bin/bash
set -euo pipefail

USAGE="usage: build-cab.sh <app-bin> <version> <out-cab>
Packs the application image <app-bin> (fhs-cec-app.bin) into an fwupd cabinet <out-cab>
for firmware <version> (X.Y.Z). Needs fwupdtool; FWUPDTOOL overrides its path."

VENDOR_ID=0x3a4c
PRODUCT_ID=0x4663
COMPONENT_ID=com.futo.fhs.CecAdapter.firmware
DEVICE_GUID=e4d32d31-beb8-5e84-ae0b-5359d80e105b
MAX_MAJOR=15
MAX_MINOR=15
MAX_PATCH=255
DFU_FILE=fhs-cec-firmware.dfu

app_bin="${1:?$USAGE}"
version="${2:?$USAGE}"
out_cab="${3:?$USAGE}"
fwupdtool="${FWUPDTOOL:-fwupdtool}"

if [[ ! "$version" =~ ^(0|[1-9][0-9]{0,2})\.(0|[1-9][0-9]{0,2})\.(0|[1-9][0-9]{0,2})$ ]]; then
  echo "ERROR: version must be X.Y.Z, got ${version}" >&2
  exit 1
fi
major="${BASH_REMATCH[1]}"
minor="${BASH_REMATCH[2]}"
patch="${BASH_REMATCH[3]}"
if ((major > MAX_MAJOR || minor > MAX_MINOR || patch > MAX_PATCH)); then
  echo "ERROR: ${version} does not fit bcdDevice (major and minor up to ${MAX_MINOR}, patch up to ${MAX_PATCH})" >&2
  exit 1
fi
release="$(printf '0x%04x' $(((major << 12) | (minor << 8) | patch)))"

if [ ! -s "$app_bin" ]; then
  echo "ERROR: ${app_bin} is missing or empty" >&2
  exit 1
fi
app_data="$(base64 < "$app_bin" | tr -d '\n')"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

cat > "${work}/dfu.builder.xml" << EOF
<firmware gtype="FuDfuFirmware">
  <vendor>${VENDOR_ID}</vendor>
  <product>${PRODUCT_ID}</product>
  <release>${release}</release>
  <data>${app_data}</data>
</firmware>
EOF

cat > "${work}/fhs-cec.metainfo.xml" << EOF
<?xml version="1.0" encoding="UTF-8"?>
<component type="firmware">
  <id>${COMPONENT_ID}</id>
  <name>FHS CEC Adapter</name>
  <summary>Firmware for the FHS HDMI-CEC USB adapter</summary>
  <description>
    <p>Application firmware for the FUTO Home Server HDMI-CEC USB adapter. The adapter's DFU bootloader keeps the previous firmware and restores it if the new one fails to start.</p>
  </description>
  <provides>
    <firmware type="flashed">${DEVICE_GUID}</firmware>
  </provides>
  <url type="homepage">https://github.com/futo-org/fhs-hdmi-cec-dongle</url>
  <metadata_license>CC0-1.0</metadata_license>
  <project_license>LicenseRef-Source-First-1.1</project_license>
  <developer_name>FUTO</developer_name>
  <releases>
    <release version="${version}">
      <checksum target="content" filename="${DFU_FILE}"/>
      <description>
        <p>Firmware ${version}. See https://github.com/futo-org/fhs-hdmi-cec-dongle/releases/tag/firmware-v${version}</p>
      </description>
    </release>
  </releases>
  <custom>
    <value key="LVFS::VersionFormat">triplet</value>
    <value key="LVFS::UpdateProtocol">org.usb.dfu</value>
  </custom>
</component>
EOF

"$fwupdtool" firmware-build "${work}/dfu.builder.xml" "${work}/${DFU_FILE}"
"$fwupdtool" build-cabinet "$out_cab" "${work}/${DFU_FILE}" "${work}/fhs-cec.metainfo.xml"
