#!/bin/sh
# Keep the kext's address map fresh in the background (map_install --follow):
#   make map-install && sudo tools/install_map_follow.sh [AA:BB:CC:DD:EE:FF ...]
# Undo: sudo tools/install_map_follow.sh remove
set -eu
[ "$(id -u)" = 0 ] || { echo "run with sudo" >&2; exit 1; }
label=org.franciumos.broadtek.mapfollow
plist=/Library/LaunchDaemons/$label.plist
dir=/usr/local/libexec/broadtek-map
args=
if [ "${1:-}" != remove ]; then
    for a in "$@"; do
        echo "$a" | grep -Eq '^([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}$' || { echo "not an address: $a" >&2; exit 2; }
        args="$args<string>$a</string>"
    done
    bin="$(cd "$(dirname "$0")/.." && pwd)/build/out/map_install"
    [ -x "$bin" ] || { echo "build it first: make map-install" >&2; exit 1; }
fi
launchctl bootout system "$plist" 2>/dev/null || true
if [ "${1:-}" = remove ]; then
    rm -f "$plist" /var/log/broadtek-mapfollow.log; rm -rf "$dir"
    echo "removed"
    exit 0
fi
mkdir -p "$dir"
cp "$bin" "$dir/map_install"
chown -R root:wheel "$dir"; chmod 755 "$dir" "$dir/map_install"
cat > "$plist" <<P
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>Label</key><string>$label</string>
<key>ProgramArguments</key><array><string>$dir/map_install</string><string>--follow</string>$args</array>
<key>RunAtLoad</key><true/>
<key>KeepAlive</key><true/>
<key>ThrottleInterval</key><integer>10</integer>
<key>StandardOutPath</key><string>/var/log/broadtek-mapfollow.log</string>
<key>StandardErrorPath</key><string>/var/log/broadtek-mapfollow.log</string>
</dict></plist>
P
chown root:wheel "$plist"; chmod 644 "$plist"
plutil -lint "$plist" >/dev/null
launchctl bootstrap system "$plist"
echo "installed; see /var/log/broadtek-mapfollow.log"
