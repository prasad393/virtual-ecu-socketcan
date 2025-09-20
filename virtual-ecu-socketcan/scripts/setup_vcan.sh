#!/usr/bin/env bash
set -e
sudo modprobe vcan || true
sudo ip link add dev vcan0 type vcan || true
sudo ip link set up vcan0
ip -details -brief link show vcan0
echo "vcan0 ready."
