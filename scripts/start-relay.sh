#!/bin/sh
# Starts the relay between Claude and Aseprite, unless it is already running. It runs until
# it is stopped. Then in Aseprite: File > Scripts > claude-bridge.
listening() { if command -v ss >/dev/null; then ss -ltn; else netstat -an | grep LISTEN; fi; }
if listening | grep -q '127.0.0.1:9878 '; then echo "the relay is already running"; exit 0; fi
cd "$HOME/tools/aseprite-live-mcp" || exit 1
exec "$HOME/.local/bin/uv" run --no-project --with websockets python bridge/relay_server.py
