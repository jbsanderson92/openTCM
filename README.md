# openTCM — 2003–2006 Saab 9-3 (9440) Transmission Control Module Protocol & Specification

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

Open-source, clean-room technical specification for the **Aisin Warner AW55-50SN (`FA 57`) 5-Speed Automatic Transmission Control Module (TCM)** on the **2003–2006 Saab 9-3 (9440)** (`SW Rev. 55560822 AA`, Renesas `SH7055`), documented from bench diagnostics and observable P-Bus telemetry. Defines every P-Bus CAN descriptor, RAM unpack offset, Sentronic `+/-` manual shift bitfield, and emulation contract for manual swaps or custom paddle-shift controllers.

> [!CAUTION]
> **Safety & Hardware Note:** This specification is provided "as is" without warranty of any kind; use at your own risk. On automatic-equipped vehicles (`AUT`), the P-Bus backbone passes physically through the TCM connector (`Pins 36/35` ↔ `Pins 25/26`), and Trionic 8 / ESP monitor `0x128`, `0x150`, `0x320`, and `0x518` for Park/Neutral cranking interlocks and torque intervention. Verify harness continuity and shift-gate interlocks before testing on a vehicle.

---

## Table of Contents

- [1. System Architecture & Node Identity](#1-system-architecture--node-identity)
- [2. MCU Architecture & Memory Map (`55560822 AA`)](#2-mcu-architecture--memory-map-55560822-aa)
- [3. CAN Protocol Specification (TX & RX Matrices)](#3-can-protocol-specification-tx--rx-matrices)
  - [3.1 Transmit Matrix — TCM → P-Bus (`0x04DC04`, 6 Handles)](#31-transmit-matrix--tcm--p-bus-0x04dc04-6-handles)
  - [3.2 Receive Matrix — P-Bus → TCM (`0x04DD30`, 14 Handles)](#32-receive-matrix--p-bus--tcm-0x04dd30-14-handles)
- [4. Bit-Level Frame & Signal Definitions](#4-bit-level-frame--signal-definitions)
  - [4.1 `0x2F0` — Sentronic Shift Up (`+`) & Shift Down (`-`) (`CIM → TCM`, `DLC = 8`)](#41-0x2f0--sentronic-shift-up---shift-down---cim--tcm-dlc--8)
  - [4.2 `0x388` — Secondary Shifter Gate & Mode Flags (`CIM → TCM`, `DLC = 8`)](#42-0x388--secondary-shifter-gate--mode-flags-cim--tcm-dlc--8)
- [5. Behavioral State Machine & Diagnostics](#5-behavioral-state-machine--diagnostics)
- [6. Platform-Agnostic C99 Reference Implementation](#6-platform-agnostic-c99-reference-implementation)
- [7. Saab 9-3 (9440) Open-Source Ecosystem](#7-saab-9-3-9440-open-source-ecosystem)
- [8. Support, Legal Notice & Disclaimer](#8-support-legal-notice--disclaimer)

---

## 1. System Architecture & Node Identity

The TCM sits exclusively on **P-Bus (`500 kbps`)** alongside Trionic 8, ESP/ABS, and CIM. It has no physical connection to I-Bus (CIM bridges `0x320` gear display onto I-Bus `0x230` for MIU and ICM2).

| Parameter | Value |
| :--- | :--- |
| **Component Reference** | `502a` (`FA 57` — Aisin Warner **AW55-50SN** 5-speed automatic w/ Sentronic) |
| **P-Bus Harness Pins** | `Pin 36` (`CAN-H` in) / `Pin 35` (`CAN-L` in) ↔ `Pin 25` (`CAN-H` out) / `Pin 26` (`CAN-L` out) |
| **MCU** | **Renesas SH-2 (`SH7055`)** (32-bit Big-Endian, `512 KB` flash, `32 KB` RAM `0xFFFF6000`–`0xFFFFDFFF`) |
| **Software Revision** | **`55560822 AA`** (MY06 B207R) |
| **OBD-II / GMLAN Diag** | Physical RX **`0x7E1`** / Functional RX **`0x7DF`** → USDT **`0x7E9`**, UUDT **`0x5E9`** |

---

## 2. MCU Architecture & Memory Map (`55560822 AA`)

Renesas `SH7055` (`SH-2`) memory layout (`0x010000`–`0x04DF20`):

| Region | Address Range | Contents |
| :--- | :--- | :--- |
| **Exception Vectors** | `0x010000`–`0x0103FF` | SH7055 reset & interrupt vector table (`Initial SP = 0xFFFFDFF0`) |
| **P-Bus TX Packers** | `0x011E96`–`0x012463` | Signal packers for `0x128`, `0x150`, `0x320`, and `0x518` |
| **P-Bus RX Unpackers** | `0x012464`–`0x012D47` | All 14 RX handlers (`0x2F0` @ `0x012880`, `0x388` @ `0x012C20`), writing into struct `0xFFFF8732` |
| **RX Struct Accessor** | `0x012D48`–`0x012D4D` | `uint8_t get_can_rx_byte(uint8_t offset)` → `*(volatile uint8_t *)(0xFFFF8732 + offset)` |
| **Sentronic Arbitrator** | `0x04A56E`–`0x04A584` | Mutual-exclusion check on `0x2F0` `b0` bits `0x04` and `0x02` |
| **P-Bus TX Table** | `0x04DC04`–`0x04DC7B` | `6 × 20-byte` TX descriptors (`u32 id`, `u16 dlc`, flags, `u16 period_ms`, `u16 min_ms`, `u32 fn_ptr`) |
| **P-Bus RX Table** | `0x04DD30`–`0x04DE47` | `14 × 20-byte` RX descriptors (`0x102`..`0x7E1`) |
| **Diag Service Table** | `0x04DE48`–`0x04DF20` | GMLAN/OBD-II service dispatch (`0x10`, `0x1A`, `0x20`, `0x23`, `0x28`, `0x2C`, `0x3E`, `0xA9`) |

---

## 3. CAN Protocol Specification (TX & RX Matrices)

### 3.1 Transmit Matrix — TCM → P-Bus (`0x04DC04`, 6 Handles)

| CAN ID | DLC | Period / Trigger | SH-2 TX Handler | Role & Consumers | Example Payload (Hex) |
| :--- | :---: | :--- | :---: | :--- | :--- |
| **`0x150`** | 8 | `5 ticks` (`10 ms`) | `0x011EFA` | **High-Rate TCM Status:** converter clutch, turbine speed & active ratio (to T8) | `00 00 00 00 00 00 00 00` |
| **`0x128`** | 8 | `10 ticks` (`20 ms`) | `0x011E96` | **Shift Torque Reduction Request:** spark/air intervention during shifts (to T8) | `00 00 00 00 00 00 00 00` |
| **`0x320`** | 8 | `50 ticks` (`100 ms`) | `0x0120F0` | **Gear Display (`P/R/N/D/M1–M5`), Park/Neutral, Winter & Fault Flag** (`b3[0]`) | `00 00 00 00 00 00 00 00` |
| **`0x518`** | 8 | `500 ticks` (`1000 ms`) | `0x0123F6` | **Slow TCM Telemetry:** ATF temperature (`b1` = `T_C + 40`) & adaptive status | `00 50 00 00 00 00 00 00` |
| **`0x7E9`** | 8 | Event (on `0x7E1`) | `0x012DDE` | **ISO-TP / GMLAN / OBD-II Physical Diagnostic Response** (USDT) | `01 7E 00 00 00 00 00 00` |
| **`0x5E9`** | 8 | Event (on `0xA9`/`0xAA`) | `0x012DDE` | **GMLAN Diagnostic Data Stream** (UUDT DTCs & DPIDs) | `81 00 00 00 7E 00 00 00` |

### 3.2 Receive Matrix — P-Bus → TCM (`0x04DD30`, 14 Handles)

| CAN ID | DLC | Timeout | SH-2 RX Handler | Source | Role & Signals Unpacked | Example Payload (Hex) |
| :--- | :---: | :---: | :---: | :--- | :--- | :--- |
| `0x102` | 8 | — | `0x012CF2` | CIM | Powertrain / gateway sync broadcast | `00 00 00 00 00 00 00 00` |
| **`0x110`** | 8 | `5` | `0x012464` | Trionic 8 | Engine RPM, delivered torque & accelerator pedal position | `80 03 52 00 00 00 00 00` |
| **`0x120`** | 8 | `5` | `0x012594` | Trionic 8 | Driver requested torque, throttle angle & torque bounds | `80 14 00 00 00 00 00 00` |
| **`0x140`** | 8 | `5` | `0x012BCE` | CIM | Ignition `+15` state, crank status & rolling counter | `C0 03 20 FC E0 00 00 00` |
| **`0x280`** | 8 | `10` | `0x012AB0` | ESP / ABS | **4-Corner Wheel Speeds** (`4 × 15-bit` BE, `50 ms`) | `80 00 80 00 80 00 80 00` |
| **`0x2F0`** | 8 | `50` | `0x012880` | CIM | **Sentronic Shift Up (`+`) / Down (`-`)**, brake & cruise switches | `2C 50 E0 40 00 00 00 00` |
| **`0x300`** | 8 | `50` | `0x012638` | Trionic 8 | Engine coolant temperature & primary powertrain telemetry | `00 40 00 00 00 00 65 20` |
| **`0x301`** | 8 | `50` | `0x0127E8` | Trionic 8 | Secondary powertrain load, barometric & fault status | `00 00 00 00 00 00 00 00` |
| **`0x380`** | 8 | `50` | `0x012950` | ESP / ABS | Stability intervention active, brake switch & ABS fault status | `00 00 00 00 00 00 00 00` |
| `0x381` | 8 | `50` | `0x0129F6` | ESP / ABS | Secondary lateral/chassis dynamics | `00 00 00 00 00 00 00 00` |
| **`0x388`** | 8 | `50` | `0x012C20` | CIM | **Sentronic M-Gate & Column Shifter Mode Flags** | `00 00 00 80 00 08 00 00` |
| `0x510` | 8 | `500` | `0x012A54` | Trionic 8 | Slow engine/ambient configuration & thermal status | `00 82 00 00 00 00 00 00` |
| `0x7DF` | 8 | — | `0x012C9E` | Tester | Functional OBD-II diagnostic broadcast | `02 01 00 00 00 00 00 00` |
| **`0x7E1`** | 8 | — | `0x012CC8` | Tester | **Physical ISO-TP / GMLAN Diagnostic Request to TCM** | `01 3E 00 00 00 00 00 00` |

---

## 4. Bit-Level Frame & Signal Definitions

### 4.1 `0x2F0` — Sentronic Shift Up (`+`) & Shift Down (`-`) (`CIM → TCM`, `DLC = 8`)

Handler `0x012880` unpacks 10 discrete boolean flags into `0xFFFF8732 + 0x03..0x0D`. At `0x04A56E`–`0x04A584`, the TCM enforces a **mutual-exclusion guard** on offsets `+0x06` and `+0x07`—asserting both `0x04` and `0x02` simultaneously (`0x06`) is rejected as a switch fault.

| Byte | Bit(s) | Mask | Struct Offset | Function |
| :---: | :---: | :---: | :---: | :--- |
| **0** | `2` | `0x04` | `+0x06` (`0xFFFF8738`) | **Sentronic Shift Request A** (`+` / `-`, mutually exclusive with Bit 1) |
| **0** | `1` | `0x02` | `+0x07` (`0xFFFF8739`) | **Sentronic Shift Request B** (`-` / `+`, mutually exclusive with Bit 2) |
| **0** | `7, 6, 3, 0` | `0x80, 0x40, 0x08, 0x01` | `+0x03..0x08` | Column / cruise / lockout flags |
| **2** | `7, 6, 4` | `0x80, 0x40, 0x10` | `+0x09..0x0C` | Secondary powertrain/switch flags |
| **3** | `6` | `0x40` | `+0x0D` | Nominal status flag (`0x40` steady at KOEO) |

> [!TIP]
> **External Paddle-Shift Control:** While the shifter is in the **M-gate (Sentronic)**, pulse **either** `0x04` **or** `0x02` in `0x2F0` Byte 0 for **100–150 ms** (2–3 P-Bus cycles), then clear back to `0`. Never set `0x06`.

### 4.2 `0x388` — Secondary Shifter Gate & Mode Flags (`CIM → TCM`, `DLC = 8`)

| Byte | Bit(s) | Mask | Struct Offset | Function |
| :---: | :---: | :---: | :---: | :--- |
| **3** | `7` | `0x80` | `+0x2A` (`0xFFFF875C`) | 1-bit shifter gate validity flag |
| **5** | `4:3` | `0x18` (`>> 3`) | `+0x2B` (`0xFFFF875D`) | 2-bit Sentronic / Winter mode enum (`0`–`3`) |

---

## 5. Behavioral State Machine & Diagnostics

- **Manual-Transmission Swap Emulation (`AUT → MAN`):** If an AW55-50SN is replaced with an F35/F40 manual gearbox without reconfiguring T8/ESP/CIM to manual configuration, emulating `0x150` (`10 ms`), `0x128` (`20 ms`, zero torque reduction), `0x320` (`100 ms`, Park/Neutral asserted when clutch depressed, `b3[0] = 0` no warning), and `0x518` (`1000 ms`, nominal ATF temp) prevents `U0101` / `U2106` missing-TCM faults and satisfies T8's cranking interlock.
- **GMLAN / OBD-II Diagnostics (`0x7E1` → `0x7E9` / `0x5E9`):**
  - `FE 01 28` on `0x101` (or `01 28` on `0x7E1`, `DisableNormalComm`) mutes periodic TX (`0x150`, `0x128`, `0x320`, `0x518`); `FE 01 20` / `01 20` (`ReturnToNormal`) resumes.
  - `0xA9` (`ReadDiagnosticInformation`, `03 A9 81 10`) streams DTCs on `0x5E9`, terminating with **`81 00 00 00 7E`** when fault-free.

---

## 6. Platform-Agnostic C99 Reference Implementation

```c
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef enum {
    SHIFT_IDLE = 0,
    SHIFT_UP   = 1, /* 0x2F0 b0 bit 2 (0x04) */
    SHIFT_DOWN = 2  /* 0x2F0 b0 bit 1 (0x02) */
} sentronic_cmd_t;

typedef struct {
    bool     comm_muted;
    bool     manual_mode;
    uint8_t  current_gear; /* 1..5 */
    uint8_t  target_gear;  /* 1..5 */
    uint32_t last_10ms;
    uint32_t last_20ms;
    uint32_t last_100ms;
    uint32_t last_1000ms;
} opentcm_t;

extern void pbus_tx(uint16_t can_id, const uint8_t *data, uint8_t dlc);

/* 1. Command a stock AW55-50SN TCM to shift via P-Bus 0x2F0 */
static inline void tcm_send_sentronic_shift(sentronic_cmd_t cmd, uint8_t base_b0) {
    uint8_t f2f0[8] = { (uint8_t)(base_b0 & (uint8_t)~0x06u), 0x50u, 0xE0u, 0x40u, 0, 0, 0, 0 };
    if (cmd == SHIFT_UP)        f2f0[0] |= 0x04u;
    else if (cmd == SHIFT_DOWN) f2f0[0] |= 0x02u;
    pbus_tx(0x2F0u, f2f0, 8u);
}

/* 2. Standalone openTCM RX handler (for manual-swap emulation) */
static inline void opentcm_on_pbus_rx(opentcm_t *t, uint16_t id,
                                      const uint8_t *d, uint8_t dlc) {
    if (id == 0x2F0u && dlc >= 1u && t->manual_mode) {
        bool up   = (d[0] & 0x04u) != 0u;
        bool down = (d[0] & 0x02u) != 0u;
        if (up && !down && t->target_gear < 5u) t->target_gear++;
        if (down && !up && t->target_gear > 1u) t->target_gear--;
    } else if (id == 0x101u && dlc >= 3u && d[0] == 0xFEu && (d[1] & 0xF0u) == 0x00u) {
        if (d[2] == 0x28u) t->comm_muted = true;
        if (d[2] == 0x20u) t->comm_muted = false;
    } else if (id == 0x7E1u && dlc >= 2u && (d[0] & 0xF0u) == 0x00u) {
        if (d[1] == 0x28u) t->comm_muted = true;
        if (d[1] == 0x20u) t->comm_muted = false;
        if (d[1] == 0xA9u) {
            const uint8_t no_dtcs[8] = { 0x81u, 0x00u, 0x00u, 0x00u, 0x7Eu, 0, 0, 0 };
            pbus_tx(0x5E9u, no_dtcs, 8u);
        }
    }
}

/* 3. Standalone openTCM periodic scheduler */
static inline void opentcm_tick(opentcm_t *t, uint32_t now_ms) {
    if (t->comm_muted) return;
    static const uint8_t zeros[8] = {0};

    if ((now_ms - t->last_10ms) >= 10u) {
        pbus_tx(0x150u, zeros, 8u);
        t->last_10ms = now_ms;
    }
    if ((now_ms - t->last_20ms) >= 20u) {
        pbus_tx(0x128u, zeros, 8u);
        t->last_20ms = now_ms;
    }
    if ((now_ms - t->last_100ms) >= 100u) {
        uint8_t f320[8] = { t->current_gear, (uint8_t)(t->manual_mode ? 0x01u : 0x00u), 0, 0, 0, 0, 0, 0 };
        pbus_tx(0x320u, f320, 8u);
        t->last_100ms = now_ms;
    }
    if ((now_ms - t->last_1000ms) >= 1000u) {
        const uint8_t f518[8] = { 0x00u, 0x78u, 0, 0, 0, 0, 0, 0 }; /* 80 C ATF nominal */
        pbus_tx(0x518u, f518, 8u);
        t->last_1000ms = now_ms;
    }
}
```

---

## 7. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite:

| Repository | Target Module / Tool | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | **Master Vehicle Network & DIY Guide** | P + I + O + HPD | Topology, complete CAN ID directory & clean-room analysis / memory-map guide |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `SID-HPD` UART protocol & Virtual O-Bus emulation |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | P↔I gateway, `SAS` (`0x130`), stalks (`0x290`/`0x2B0`/`0x2F0`) & ignition (`0x060`) |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 ECM (`55569581`) | P-Bus | Dual-`MC68332` architecture, powertrain telemetry & GMLAN diagnostics |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` TCM (`55560822 AA`) | P-Bus | *(This repository)* `SH7055` CAN tables, Sentronic `+/-` shifting & manual-swap emulation |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I-Bus | Exterior lights (`0x300`), blink master (`0x211`), chimes (`0x490`) & RTC (`0x520`) |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | Cluster gauges, odometer (`0x450`), telltales & `openmiu.h` reference |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | Front lights (`0x370`), 4-stage `78K0` output pipeline & underhood relays |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake (`0x380`), `PROFET` PWM banks & `0xAE` CPID bitmaps |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | Climate requests (`0x400`) & 63-entry `0xAE` CPID table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master door switches (`0x320`), LHD/RHD adaptation & `CPID 0x01` window control |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger door (`0x330`), curb-tilt mirror & `CPID 0x01` window control |
| **[`Saab93miuPCemu`](https://github.com/jbsanderson92/Saab93miuPCemu)** | Standalone MIU Sim-Rig Controller | I-Bus | `ESP32-S3` + `TH8056` `SWCAN` bench wiring, Arduino `TWAI` & SimHub/Python |

---

## 8. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, and access-control protocols are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `Trionic`, `Aisin`, `Valeo`, `Delphi`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, `ESP32`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/odometer regulations, and off-road or bench validation before operation. Always verify wiring, shift-lock interlocks, and vehicle stability before operating modified drivetrain hardware.
