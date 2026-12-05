# openTCM — Saab 9-3 (2003–2006 / 9440) Transmission Control Module Protocol & Emulation Specification

> [!CAUTION]
> **Disclaimer:** This software is provided "as is", without warranty of any kind. I am not responsible for any damage, data loss, or other consequences resulting from your use of this project. Use at your own risk.

## Support

If you find this project useful and want to fuel more 3AM builds, consider [buying me a coffee / donating via PayPal](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD).

---

A hardware-agnostic, clean-room technical specification for understanding, monitoring, commanding, or replicating the **TCM (Transmission Control Module — Aisin AW55-50SN 5-Speed Automatic)** on a 2003–2006 Saab 9-3 (9440 / Trionic 8).

All CAN IDs, DLCs, periods, RAM struct offsets, and SH-2 handler addresses below are verified directly from GlobalTIS **`01_MOD2865_55560822AA.gbf`** (MY06 B207R AW55-50SN, Renesas SH7055).

---

## 1. Bus Architecture & Node Identity

The TCM sits exclusively on **P-Bus (500 kbps)** alongside Trionic 8, ESP/ABS, and the CIM. It does **not** connect to I-Bus and does **not** participate in the `0x040` immobilizer handshake.

| Parameter | Value |
| :--- | :--- |
| **Physical Bus** | **P-Bus** (500 kbps, 11-bit standard IDs) |
| **Transmission** | Aisin Warner **AW55-50SN** (5-speed automatic with Sentronic manual mode) |
| **Immobilizer Role** | **None** |
| **Physical Diag Request (RX)** | `0x7E1` (ISO 15765-2 / ISO-TP) |
| **Functional Diag Request (RX)** | `0x7DF` (OBD-II / GMLAN functional) |
| **Physical Diag Response (TX)** | `0x7E9` (USDT) / `0x5E9` (UUDT DTC & live stream) |

---

## 2. Complete TCM Transmit (TX) Matrix (`0x4DC04`–`0x4DC7B`)

Extracted from the 20-byte-per-entry P-Bus TX descriptor table at `0x4DC04`:

| CAN ID | DLC | Period (ticks) | SH-2 TX Handler | Role |
| :--- | :---: | :---: | :---: | :--- |
| **`0x150`** | 8 | `5` | `0x011EFA` | **High-Rate TCM Status** (clutch, line pressure & active gear state to T8) |
| **`0x128`** | 8 | `10` | `0x011E96` | **Torque Reduction & Shift Intervention Request** (to Trionic 8) |
| **`0x320`** | 8 | `50` | `0x0120F0` | **Gear Display (`P/R/N/D/M1–M5`), Winter Mode & Sentronic Status** |
| **`0x518`** | 8 | `500` | `0x0123F6` | **Slow TCM Telemetry** (ATF temperature & status) |
| **`0x7E9`** | 8 | Event | `0x012DDE` | **GMLAN / OBD-II Physical Diagnostic Response** |
| **`0x5E9`** | 8 | Event | `0x012DDE` | **GMLAN UUDT DTC & Telemetry Stream** |

---

## 3. Complete TCM Receive (RX) Matrix (`0x4DD30`–`0x4DE47`)

Extracted from the 14-entry P-Bus RX descriptor table at `0x4DD30`:

| CAN ID | DLC | Timeout | SH-2 RX Handler | Source / Role |
| :--- | :---: | :---: | :---: | :--- |
| **`0x102`** | 8 | `0` | `0x012CF2` | Powertrain / Sync |
| **`0x110`** | 8 | `5` | `0x012464` | **Trionic 8** — Engine Torque, RPM & Accelerator Pedal |
| **`0x120`** | 8 | `5` | `0x012594` | **Trionic 8 / CIM** — Powertrain & Ignition/Start Status |
| **`0x140`** | 8 | `5` | `0x012BCE` | **CIM** — Key-Good / Ignition Status |
| **`0x280`** | 8 | `10` | `0x012AB0` | **CIM / Chassis** — Brake Switch, Shifter & Cruise |
| **`0x2F0`** | 8 | `50` | `0x012880` | **CIM** — **Sentronic Shift Up (`+`) / Shift Down (`-`)** & Column Switches |
| **`0x300`** | 8 | `50` | `0x012638` | **ESP / ABS** — Front Wheel Speeds |
| **`0x301`** | 8 | `50` | `0x0127E8` | **ESP / ABS** — Rear Wheel Speeds |
| **`0x380`** | 8 | `50` | `0x012950` | **ESP / Chassis** — Vehicle Dynamics |
| **`0x381`** | 8 | `50` | `0x0129F6` | **ESP / Chassis** — Secondary Dynamics |
| **`0x388`** | 8 | `50` | `0x012C20` | **CIM / Shifter** — Sentronic Gate / Mode Flags |
| **`0x510`** | 8 | `500` | `0x012A54` | **CIM / BCM** — Vehicle Config & Status |
| **`0x7DF`** | 8 | `0` | `0x012C9E` | **OBD-II Functional Diagnostic Request** |
| **`0x7E1`** | 8 | `0` | `0x012CC8` | **TCM Physical Diagnostic Request** |

---

## 4. Commanding Sentronic Shift Up (`+`) & Shift Down (`-`)

All CAN RX handlers unpack fields into a single TCM RAM struct rooted at **`0xFFFF8732`**, read via the 6-byte accessor `get_can_rx_byte(offset)` at **`0x012D48`**.

### `0x2F0` — Primary Sentronic Shift Request (`0x012880`, DLC `8`, P-Bus)
The TCM unpacks 10 discrete boolean flags from `0x2F0` into `0xFFFF8732 + 0x03..0x0D`. At **`0x4A56E`–`0x4A584`**, the shift logic reads offsets `0x06` and `0x07` with a **mutual-exclusion guard** (if both bits are set simultaneously, the TCM ignores the request):

| Byte | Bit | Mask | Struct Offset | Function |
| :---: | :---: | :---: | :---: | :--- |
| **0** | **Bit 2** | `0x04` | `+0x06` (`0xFFFF8738`) | **Sentronic Shift Request A** (`+` / `-` — mutually exclusive with Bit 1) |
| **0** | **Bit 1** | `0x02` | `+0x07` (`0xFFFF8739`) | **Sentronic Shift Request B** (`-` / `+` — mutually exclusive with Bit 2) |
| **0** | Bits `7, 6, 3, 0` | `0x80, 0x40, 0x08, 0x01` | `+0x03..0x08` | Auxiliary column / switch flags |
| **2** | Bits `7, 6, 4` | `0x80, 0x40, 0x10` | `+0x09..0x0C` | Secondary switch flags |
| **3** | Bit `6` | `0x40` | `+0x0D` | Auxiliary status flag |

### `0x388` — Secondary Sentronic / Gate State (`0x012C20`, DLC `8`, P-Bus)
| Byte | Bit(s) | Mask | Struct Offset | Function |
| :---: | :---: | :---: | :---: | :--- |
| **3** | **Bit 7** | `0x80` | `+0x2A` (`0xFFFF875C`) | 1-bit mode / validity flag |
| **5** | **Bits 3–4** | `0x18` (`>> 3`) | `+0x2B` (`0xFFFF875D`) | 2-bit enum (`0`–`3`) |

> **Practical Note:** To trigger a manual shift from an external controller (like `openCIM` or an ESP32 paddle adapter), pulse **either** `0x04` **or** `0x02` in **`0x2F0` Byte 0** for **100–150 ms** (2–3 P-Bus frames at 50 ms) while the transmission is in **M-gate (Sentronic)**, then return the bit to `0`. Never assert `0x06` (both bits) at the same time.

---

## 5. Factory TCM Firmware Map (`55560822 AA`)

Verified from GlobalTIS **`01_MOD2865_55560822AA.gbf`** (MY06 B207R):

* **MCU:** **Renesas SH-2 (SH7055)** (32-bit Big-Endian, 512 KB flash, 32 KB internal RAM `0xFFFF6000`–`0xFFFFDFFF`, initial SP `0xFFFFDFF0`)
* **GBF TransferData Chunk Stride:** **`16` bytes (`0x10`)**
* **Application Flash:** `0x010000`–`0x06FFFF` (393,216 bytes)

| Region | Address Range | Contents |
| :--- | :--- | :--- |
| **Vector Table** | `0x010000`–`0x0103FF` | SH7055 exception vectors (`SP = 0xFFFFDFF0`) |
| **CAN TX Handlers** | `0x011E96`–`0x012463` | `0x128`, `0x150`, `0x320`, `0x518` packers |
| **CAN RX Handlers** | `0x012464`–`0x012D47` | All 14 P-Bus RX unpackers (`0x2F0` @ `0x012880`, `0x388` @ `0x012C20`) |
| **RX Struct Accessor** | `0x012D48`–`0x012D4D` | `uint8_t get_can_rx_byte(uint8_t offset)` → `*(0xFFFF8732 + offset)` |
| **Sentronic Check** | `0x04A56E`–`0x04A584` | Mutual-exclusion check on `0x2F0` b0 bits `0x04` & `0x02` |
| **P-Bus TX Table** | `0x04DC04`–`0x04DC7B` | 6 active TX descriptors (`0x150`, `0x128`, `0x320`, `0x518`, `0x7E9`, `0x5E9`) |
| **P-Bus RX Table** | `0x04DD30`–`0x04DE47` | 14 active RX descriptors (`0x102`..`0x7E1`) |
| **Diag Service Table** | `0x04DE48`–`0x04DF20` | GMLAN/OBD-II service dispatch (`0x10`, `0x1A`, `0x20`, `0x23`, `0x27`, `0x28`, `0x2C`) |

---

## 6. Clean-Room `openTCM` Reference & Shift Commander (C99)

```c
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    SHIFT_IDLE = 0,
    SHIFT_UP   = 1,   // 0x2F0 b0 bit 2 (0x04) — swap with SHIFT_DOWN if inverted on your column
    SHIFT_DOWN = 2    // 0x2F0 b0 bit 1 (0x02)
} sentronic_cmd_t;

typedef struct {
    bool     comm_muted;
    uint8_t  current_gear;     // 1..5
    uint8_t  target_gear;      // 1..5
    bool     manual_mode;
    uint32_t last_50ms;
    uint32_t last_500ms;
} opentcm_t;

void pbus_tx(uint32_t id, const uint8_t *data, uint8_t dlc);

// --- 1. Command a real AW55-50SN TCM to shift via P-Bus 0x2F0 ---
void tcm_send_sentronic_shift(sentronic_cmd_t cmd, uint8_t base_b0) {
    uint8_t f2f0[8] = { (uint8_t)(base_b0 & ~0x06), 0, 0, 0, 0, 0, 0, 0 };
    if (cmd == SHIFT_UP)        f2f0[0] |= 0x04;  // Bit 2 only
    else if (cmd == SHIFT_DOWN) f2f0[0] |= 0x02;  // Bit 1 only
    pbus_tx(0x2F0, f2f0, 8);
}

// --- 2. Standalone openTCM RX handler (when emulating TCM) ---
void opentcm_on_pbus_rx(opentcm_t *t, uint32_t id, const uint8_t *d, uint8_t dlc) {
    if (id == 0x2F0 && dlc >= 1 && t->manual_mode) {
        bool up   = (d[0] & 0x04) != 0;
        bool down = (d[0] & 0x02) != 0;
        if (up && !down && t->target_gear < 5) t->target_gear++;
        if (down && !up && t->target_gear > 1) t->target_gear--;
    }
    else if (id == 0x7E1 && dlc >= 2) {
        if (d[1] == 0x28) t->comm_muted = true;
        if (d[1] == 0x20) t->comm_muted = false;
    }
}

// --- 3. Standalone openTCM periodic tick ---
void opentcm_tick(opentcm_t *t, uint32_t now_ms) {
    if (t->comm_muted) return;

    if (now_ms - t->last_50ms >= 50) {
        uint8_t f320[8] = {
            t->current_gear,
            (uint8_t)(t->manual_mode ? 0x01 : 0x00),
            0, 0, 0, 0, 0, 0
        };
        pbus_tx(0x320, f320, 8);
        t->last_50ms = now_ms;
    }

    if (now_ms - t->last_500ms >= 500) {
        const uint8_t f518[8] = { 0x50, 0, 0, 0, 0, 0, 0, 0 }; // Nominal ATF temp stub
        pbus_tx(0x518, f518, 8);
        t->last_500ms = now_ms;
    }
}