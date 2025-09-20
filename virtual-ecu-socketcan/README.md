# Virtual ECU over SocketCAN (DBC + UDS on Linux)

A hardware-free **Linux SocketCAN** project that simulates a **UDS ECU** over **ISO‑TP** on a virtual CAN bus (`vcan0`) and publishes demo signals parsed from a **DBC** file. It includes:
- A **UDS server** (services: 0x10, 0x11, 0x22, 0x27 mock).
- A minimal **DBC parser** and a raw‑CAN publisher that emits demo frames per the DBC.
- A simple **UDS client** to query DIDs (0x22 ReadDataByIdentifier).
- **vcan** setup scripts and **CI** that builds & runs unit tests (gtest).

> Runs entirely on your PC with `vcan0` — no hardware needed.

## Quick start (Ubuntu/Debian)

### 1) Enable vcan and ISO‑TP modules once
```bash
sudo modprobe vcan
sudo modprobe can
sudo modprobe can_raw
sudo modprobe can_isotp
```

### 2) Create the virtual CAN interface
```bash
./scripts/setup_vcan.sh
# brings up vcan0
```

### 3) Build
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j
```

### 4) Run the demos
**Start the UDS ECU (server) on 0x7E8/0x7E0:**
```bash
./uds_server --iface vcan0 --rx 0x7E8 --tx 0x7E0
```

**In another terminal, query DID 0xF190 (VIN) and 0xF187 (SW ver):**
```bash
./uds_client --iface vcan0 --rx 0x7E0 --tx 0x7E8 --22 0xF190
./uds_client --iface vcan0 --rx 0x7E0 --tx 0x7E8 --22 0xF187
```

**Publish a DBC signal frame periodically:**
```bash
./can_publisher --iface vcan0 --dbc src/dbc/demo.dbc --msg DemoMessage --period 50
```

## What’s implemented

### UDS Server (ISO 14229 over ISO‑TP)
- **0x10 DiagnosticSessionControl**: default (0x01) and extended (0x03) sessions.
- **0x11 ECUReset**: responds with positive ack.
- **0x22 ReadDataByIdentifier**: supports DIDs:
  - `0xF190` → VIN `"PRASAD1234567890"` (17 bytes)
  - `0xF187` → SW version `"1.0.0"`
- **0x27 SecurityAccess** (mock): seed = `0x12 34 56 78`; key must be seed XOR `0xAA`.

### DBC
- Minimal parser handling `BO_` message and `SG_` signals with scale/offset.
- Demo DBC (`src/dbc/demo.dbc`) defines `DemoMessage` (ID 0x123) with two signals.

### Layout
```
virtual-ecu-socketcan/
├─ README.md
├─ docs/
│  └─ sequences.md
├─ src/
│  ├─ can_isotp.hpp          # ISO-TP socket setup helpers (AF_CAN/ISOTP)
│  ├─ uds_server.cpp         # UDS service loop
│  ├─ uds_client.cpp         # simple client to send 0x22 requests
│  ├─ can_publisher.cpp      # raw CAN publisher reading a tiny DBC
│  ├─ dbc/
│  │  ├─ demo.dbc
│  │  └─ parser.cpp
│  └─ CMakeLists.txt
├─ scripts/
│  ├─ setup_vcan.sh
│  └─ demo_frames.sh
├─ tests/
│  ├─ CMakeLists.txt
│  └─ test_uds.cpp
├─ CMakeLists.txt
└─ .github/workflows/ci.yml
```

## Notes
- Requires Linux with SocketCAN and the `can_isotp` kernel module.
- For a richer client (UDS over ISO‑TP), you can also use external tools like `isotpsend`/`isotprecv` if available, but this repo includes its own minimal client to keep it self‑contained.
