#!/usr/bin/env bash
cd "$(dirname "$0")"

if ! curl -s --max-time 1 http://127.0.0.1:8765/api/state >/dev/null 2>&1; then
  nohup node server.js >/tmp/tmeelab-deck.log 2>&1 &
  sleep 2
fi

if command -v xdg-open >/dev/null 2>&1; then
  xdg-open "http://127.0.0.1:8765" >/dev/null 2>&1 &
fi
echo "TMEElab Studio is running at http://127.0.0.1:8765 (logs: /tmp/tmeelab-deck.log)"
