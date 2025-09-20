#!/usr/bin/env bash
set -e
./scripts/setup_vcan.sh
echo "Start dumping vcan0 (Ctrl-C to stop)..."
candump vcan0 &
D=$!
sleep 1
echo "Sending demo frames..."
cansend vcan0 123#1122334455667788
sleep 2
kill $D || true
