#!/bin/bash
set -uo pipefail
LABEL="local.mw5500-keepalive"
launchctl bootout "gui/$(id -u)/$LABEL" 2>/dev/null || true
rm -f "$HOME/Library/LaunchAgents/$LABEL.plist"
rm -rf "$HOME/Library/Application Support/mw5500-keepalive"
echo "Uninstalled."
