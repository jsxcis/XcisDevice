# XcisDevice task list

## Open

- [ ] **Support 32-bit UIDs in the LoRa ID update**
  - **Now:** the 1284P uses only the last 4 hex digits of the UID chip's 32-bit serial number, because `SET_SENSOR_LORAID` carries a 16-bit `deviceUID`. The boot log still prints the full serial number above the `UID:` line.
  - **Limit:** two boards could share the same 4 digits (about 1 in 65,000 for any two boards). Check for a duplicate when adding a board.
  - **Full fix, if needed:** widen `deviceUID` to `uint32_t` in the XcisMessage library, then remove the `& 0xFFFF` in `Device::initialise()`:
    - `sensor_update_loraID_request` in `Message.h`
    - `createUpdatePayload()` and `processUpdatePayload()` in `XcisMessage.cpp` (use `__builtin_bswap32`)
  - **Rollout:** this changes the message format, so the gateway and nodes must be updated together, or a new command added so that older nodes keep working.

- [ ] **Fix `checksum ERR` on messages from the gateway**
  - **Problem:** the gateway appears to be built with a different `XcisMessage` version. It puts the checksum straight after the 23-byte payload, where the device expects hops, SNR and RSSI. The device expects the checksum in the last two bytes.
  - **Evidence:** a data request from gateway 148 ended `DF FF C0 87 5C F1`. `FFDF` is the correct checksum for that payload, but the device read `F15C`.
  - **Effect:** requests still work because the device prints the error and carries on, but it can't detect a corrupted message. The gateway may also misread the checksum, hops, SNR and RSSI in replies.
  - **Fix:** rebuild the gateway with the current `XcisMessage` (commit `a7ecda8` or later), then check that `checksum ERR` is gone.
  - **Then:** make the device drop messages that fail the checksum. Don't do this first, or it will ignore the current gateway.
