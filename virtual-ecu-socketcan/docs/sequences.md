# Sequences

## UDS ReadDataByIdentifier (0x22)
```
Client (0x7E0) -> ISO-TP -> ECU (0x7E8): [22 F1 90]   ; request VIN
ECU -> ISO-TP -> Client: [62 F1 90 <17-byte VIN>]
```

## DBC publishing
```
Timer -> can_publisher -> SocketCAN(vcan0): ID 0x123, payload per demo.dbc
```
