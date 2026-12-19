# BLE protocol

Service UUID: `6e696365-6d63-7533-322d-646961676e6f`

CMD characteristic (`...-636d642d0001`) is write-only. RESP (`...-7273702d0001`) is read/notify. Commands are ASCII/UTF-8, trimmed and case-insensitive: `PING` returns `PONG`; `INFO` returns firmware metadata; `STATUS` returns readiness and explicitly reports that mutating commands are disabled. Unknown commands return an error and the allow-list.
