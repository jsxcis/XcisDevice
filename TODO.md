# XcisDevice task list

## Open

- [ ] **Support 32-bit UIDs in the LoRa ID update (1284P)**
  - **Problem:** `SET_SENSOR_LORAID` carries a 16-bit `deviceUID`, but the 1284P reads a 32-bit UID from its chip. If the UID is larger than `FFFF` it never matches, so the board can't be given a LoRa ID.
  - **Symptom:** the update arrives but `UID Match` is never printed, and the STATUS LED keeps flashing.
  - **Check:** the `UID:` line in the boot log. More than four hex digits means the board is affected.
  - **Not affected:** the MEGA2560, its generated UID is kept to 16 bits (`UID::generateID()`).
  - **Fix:** widen `deviceUID` to `uint32_t` in the XcisMessage library:
    - `sensor_update_loraID_request` in `Message.h`
    - `createUpdatePayload()` and `processUpdatePayload()` in `XcisMessage.cpp` (use `__builtin_bswap32`)
  - **Rollout:** this changes the message format, so the gateway and nodes must be updated together, or a new command added so that older nodes keep working.

- [ ] **Fix `checksum ERR` on messages from the gateway**
  - **Problem:** the gateway appears to be built with a different `XcisMessage` version. It puts the checksum straight after the 23-byte payload, where the device expects hops, SNR and RSSI. The device expects the checksum in the last two bytes.
  - **Evidence:** a data request from gateway 148 ended `DF FF C0 87 5C F1`. `FFDF` is the correct checksum for that payload, but the device read `F15C`.
  - **Effect:** requests still work because the device prints the error and carries on, but it can't detect a corrupted message. The gateway may also misread the checksum, hops, SNR and RSSI in replies.
  - **Fix:** rebuild the gateway with the current `XcisMessage` (commit `a7ecda8` or later), then check that `checksum ERR` is gone.
  - **Then:** make the device drop messages that fail the checksum. Don't do this first, or it will ignore the current gateway.
