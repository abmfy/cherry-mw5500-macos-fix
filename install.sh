#!/bin/bash
# Build mw5500-keepalive and install it as a per-user LaunchAgent (no sudo needed).
set -euo pipefail
cd "$(dirname "$0")"

LABEL="local.mw5500-keepalive"
DEST="$HOME/Library/Application Support/mw5500-keepalive"
PLIST="$HOME/Library/LaunchAgents/$LABEL.plist"

make
mkdir -p "$DEST" "$HOME/Library/LaunchAgents"
launchctl bootout "gui/$(id -u)/$LABEL" 2>/dev/null || true
cp mw5500-keepalive "$DEST/mw5500-keepalive"

cat > "$PLIST" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>Label</key><string>$LABEL</string>
  <key>ProgramArguments</key><array><string>$DEST/mw5500-keepalive</string></array>
  <key>RunAtLoad</key><true/>
  <key>KeepAlive</key><true/>
  <key>ProcessType</key><string>Interactive</string>
  <key>StandardOutPath</key><string>$DEST/keepalive.log</string>
  <key>StandardErrorPath</key><string>$DEST/keepalive.log</string>
</dict>
</plist>
PLIST

launchctl bootstrap "gui/$(id -u)" "$PLIST"
echo "Installed. Log: $DEST/keepalive.log"
