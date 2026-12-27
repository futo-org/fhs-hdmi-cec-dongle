#!/usr/bin/env bash
# Prepares an Ubuntu laptop to operate the dongle at the EMC test laboratory.
set -euo pipefail

readonly TEST_PAGE_ORIGIN="https://cec.futohome.com"
readonly TEST_PAGE="$TEST_PAGE_ORIGIN/emc"
readonly USB_VID="3a4c"
readonly USB_PID="4663"
readonly CHROME_DEB_URL="https://dl.google.com/linux/direct/google-chrome-stable_current_amd64.deb"
readonly UDEV_RULE="/etc/udev/rules.d/70-fhs-cec-webusb.rules"
readonly CHROME_POLICY="/etc/opt/chrome/policies/managed/fhs-cec.json"
readonly AUTOSTART="$HOME/.config/autostart/fhs-cec-test.desktop"

if [[ $EUID -eq 0 ]]; then
	echo "Run this as the desktop user, not as root." >&2
	exit 1
fi

download_dir="$(mktemp -d)"
trap 'rm -rf "$download_dir"' EXIT
chmod 755 "$download_dir"

wget -q -O "$download_dir/chrome.deb" "$CHROME_DEB_URL"
sudo apt-get update -qq
sudo apt-get install -y "$download_dir/chrome.deb"

sudo tee "$UDEV_RULE" >/dev/null <<EOF
SUBSYSTEM=="usb", ATTR{idVendor}=="$USB_VID", ATTR{idProduct}=="$USB_PID", TAG+="uaccess"
EOF
sudo udevadm control --reload
sudo udevadm trigger --subsystem-match=usb

sudo mkdir -p "$(dirname "$CHROME_POLICY")"
sudo tee "$CHROME_POLICY" >/dev/null <<EOF
{
  "WebUsbAllowDevicesForUrls": [
    {
      "devices": [{ "vendor_id": $((16#$USB_VID)), "product_id": $((16#$USB_PID)) }],
      "urls": ["$TEST_PAGE_ORIGIN"]
    }
  ]
}
EOF

mkdir -p "$(dirname "$AUTOSTART")"
cat >"$AUTOSTART" <<EOF
[Desktop Entry]
Type=Application
Name=Dongle EMC test
Exec=google-chrome-stable --no-first-run --password-store=basic --start-maximized $TEST_PAGE
EOF

gsettings set org.gnome.desktop.session idle-delay 0
gsettings set org.gnome.desktop.screensaver lock-enabled false
gsettings set org.gnome.settings-daemon.plugins.power sleep-inactive-ac-type nothing
gsettings set org.gnome.settings-daemon.plugins.power sleep-inactive-battery-type nothing

echo "Done. Restart the laptop while it is online, and let the test page open one time."
