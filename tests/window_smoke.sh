#!/usr/bin/env bash
set -euo pipefail
# Run inside a dedicated virtual display (xvfb-run -a).
temp=$(mktemp -d)
pid=""
cleanup() {
  if [[ -n "$pid" ]]; then kill "$pid" 2>/dev/null || true; fi
  rm -rf "$temp"
}
trap cleanup EXIT
c++ -std=c++17 -Wall -Wextra -Werror tests/send_window_close.cpp -lX11 -o "$temp/send_close"

wait_for_log() {
  local log=$1 marker=$2
  for ((i=0; i<100; ++i)); do
    if grep -Fq "$marker" "$log"; then return 0; fi
    sleep 0.05
  done
  cat "$log"
  echo "Missing control marker: $marker" >&2
  return 1
}

for method in escape close; do
  ./program > "$temp/$method.log" 2>&1 &
  pid=$!
  # Wait until the real SFML window can receive input.
  ids=$(timeout 12s xdotool search --sync --onlyvisible --name '^Click for particles!$')
  window=${ids%%$'\n'*}
  # Let startup checks finish before sending control events.
  for ((i=0; i<100; ++i)); do
    if grep -q 'Unit tests complete.  Starting engine' "$temp/$method.log"; then break; fi
    sleep 0.05
  done
  grep -q 'Unit tests complete.  Starting engine' "$temp/$method.log"
  xdotool windowfocus --sync "$window"
  timeout 12s xdotool windowsize --sync "$window" 640 480
  xdotool key space
  wait_for_log "$temp/$method.log" "Simulation paused"
  xdotool mousemove --window "$window" 160 160 click 1
  xdotool key c
  wait_for_log "$temp/$method.log" "Cleared 5 particles"
  xdotool key space
  wait_for_log "$temp/$method.log" "Simulation resumed"
  xdotool mousemove --window "$window" 160 160 click 1
  sleep 0.2
  if [[ "$method" = escape ]]; then
    xdotool key Escape
  else
    "$temp/send_close" "$window"
  fi
  for ((i=0; i<100; ++i)); do
    if ! kill -0 "$pid" 2>/dev/null; then break; fi
    sleep 0.05
  done
  if kill -0 "$pid" 2>/dev/null; then
    cat "$temp/$method.log"
    echo "Window did not exit on $method" >&2
    exit 1
  fi
  wait "$pid"
  pid=""
  echo "Window exited cleanly on $method"
done
