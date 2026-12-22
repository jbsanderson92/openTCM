# openTCM — 2003–2011 Saab 9-3 (9440) Aisin AW55-50SN / AF40 Transmission Control Module Specification

<p>
  <a href="https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD"><img src="https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white" alt="Donate via PayPal" /></a>
  <a href="#table-of-contents"><img src="https://img.shields.io/badge/Docs-Table_of_Contents-1f6feb?style=for-the-badge" alt="Table of Contents" /></a>
  <a href="include/open_tcm.h"><img src="https://img.shields.io/badge/C99_Header-open__tcm.h-238636?style=for-the-badge" alt="C99 Reference Header" /></a>
  <a href="images/ng93_bus_architecture.jpg"><img src="https://img.shields.io/badge/Bus_Diagram-Click_to_Zoom-8957e5?style=for-the-badge" alt="Zoomable Bus Architecture Diagram" /></a>
  <a href="https://github.com/jbsanderson92/openLAN93ng"><img src="https://img.shields.io/badge/Suite-27_Open_Specs-30363d?style=for-the-badge" alt="openLAN93ng 27-Repo Suite" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-d29922?style=for-the-badge" alt="MIT License" /></a>
</p>

> ### A Quick Note From My Workbench
>
> Hey everyone — if you've ever chased a weird electrical gremlin on a 2003–2011 Saab 9-3, stared at a dead module wishing these networks weren't locked inside a black box, or wanted to build your own hardware for this platform, you already know why I started mapping all of this out. Every bitfield, memory table, pinout, and C99 header across these 27 `open*` repositories came out of hundreds of late nights and 3 AM sessions in the garage and at the bench—probing harnesses, logging CAN frames one switch press at a time, and buying spare modules from salvage yards so the Saab community never loses these cars to undocumented electronics.
>
> Everything here is 100% free and open-source—no paywalls, no gatekeeping, just the real numbers. If these specs saved your weekend, helped you rescue a car, or gave your own build a head start, please consider tossing a few bucks into the tip jar below. It goes straight toward coffee, spare bench modules, test leads, and keeping more 3 AM Saab projects coming. Seriously—thank you for reading, tinkering, and helping keep these cars on the road.
>
> [![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

---

Open-source, clean-room technical specification for the **Aisin Warner `AW55-50SN` (`FA 57`, 5-speed) & `AF40-6` (`TF-80SC`, 6-speed) Transmission Control Module (`TCM`)** on the **2003–2011 Saab 9-3 (`9440`)** (`OS 55560822 AA`, `Cal 55560820 AA`, Renesas `SH7055` `512 KB`). Defines the complete `512 KB` `SH7055` flash & `32 KB` SRAM map, dual diagnostic channels (`0x7E1`/`0x7E9` & `0x7E2`/`0x7EA`), `0x128`/`0x150`/`0x320`/`0x518` P-Bus broadcasts, the complete **`0x070000` (`64 KB`) shift/TCC/torque calibration specification**, the exact disassembled **`0x020B60` bitwise-NOT 32-bit Big-Endian tail checksum (`0x07FFE0..0x07FFFF`)** + OS-free delta C99 helper, normal-mode `$23` full-flash readback, `$27` (`0x032F`)-gated **`$AE 08 33` (`0x017BBC`) 486-byte shift adaptation reset**, Module-03 `.gbf` (`0x06FFEC` / `2,047`–`2,048 B` `$36 00`) flash protocol, `24` PIDs, `15` `$AE` CPIDs, and `1` `$3B` config.

> [!CAUTION]
> **Drivetrain & Flash Safety Warning:** This specification is provided "as is" without warranty of any kind; use at your own risk. On automatic-equipped vehicles (`AUT`), the P-Bus backbone passes physically through the TCM connector (`Pins 36/35` ↔ `Pins 25/26`), and `Trionic 8` / `ESP` monitor `0x128`, `0x150`, `0x320`, and `0x518` for Park/Neutral cranking interlocks and shift torque reduction. Always back up the live `64 KB` calibration via `$23`, verify all four shift/hysteresis/redline clamps and the `0x07FFF4` checksum, keep battery `>= 12.2 V`, and ensure `RPM == 0` / `PARK` before flashing.

---

## Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)

<p align="center">
  <a href="images/ng93_bus_architecture.jpg">
    <img src="images/ng93_bus_architecture.jpg" alt="Saab 9-3 (9440) Complete P-Bus, I-Bus, and O-Bus Vehicle Network Architecture Diagram" width="100%" />
  </a>
  <br />
  <sub><b>Saab 9-3 (9440) Master Vehicle Bus Architecture (<code>P-BUS</code> · <code>I-BUS</code> · <code>O-BUS</code>)</b> — <a href="images/ng93_bus_architecture.jpg"><b>Click the diagram (or click here) to open the full-resolution zoomable view</b></a></sub>
</p>

---

## Table of Contents

- [Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)](#vehicle-network-architecture-diagram-click-to-blow-up--zoom)
- [1. System Architecture & Node Identity](#1-system-architecture--node-identity)
- [2. MCU Architecture & Memory Map (`55560822 AA`)](#2-mcu-architecture--memory-map-55560822-aa)
- [3. CAN Protocol Specification (TX & RX Matrices)](#3-can-protocol-specification-tx--rx-matrices)
  - [3.1 Transmit Matrix — TCM → P-Bus (`0x04DC04`, 6 Handles)](#31-transmit-matrix--tcm--p-bus-0x04dc04-6-handles)
  - [3.2 Receive Matrix — P-Bus → TCM (`0x04DD30`, 14 Handles)](#32-receive-matrix--p-bus--tcm-0x04dd30-14-handles)
- [4. Bit-Level Frame & Signal Definitions](#4-bit-level-frame--signal-definitions)
  - [4.1 `0x2F0` — Sentronic Shift Up (`+`) & Shift Down (`-`) (`CIM → TCM`, `DLC = 8`)](#41-0x2f0--sentronic-shift-up---shift-down---cim--tcm-dlc--8)
  - [4.2 `0x388` — Secondary Shifter Gate & Mode Flags (`CIM → TCM`, `DLC = 8`)](#42-0x388--secondary-shifter-gate--mode-flags-cim--tcm-dlc--8)
- [5. Behavioral State Machine & Diagnostics](#5-behavioral-state-machine--diagnostics)
  - [5.1 Complete `SH7055` `512 KB` Flash Map, Dual Diagnostic Channels (`0x7E1` / `0x7E2`) & Normal-Mode `$23` Readback](#51-complete-sh7055-512-kb-flash-map-dual-diagnostic-channels-0x7e1--0x7e2--normal-mode-23-readback)
- [6. `0x070000` (`64 KB`) Calibration Specification & `0x020B60` Checksum (`55560820 AA`)](#6-0x070000-64-kb-calibration-specification--0x020b60-checksum-55560820-aa)
  - [6.1 Header Metadata, Gear Ratios, Torque Caps (`0x1ACA`) & Sentronic Floors (`0xC606` / `0xC60E`)](#61-header-metadata-gear-ratios-torque-caps-0x1aca--sentronic-floors-0xc606--0xc60e)
  - [6.2 `0x48`-Byte 17-Point Shift & TCC Curve Layout, `SportDrive` vs. `MAUTO` vs. Sentronic `M`, Sentinels & Clamps](#62-0x48-byte-17-point-shift--tcc-curve-layout-sportdrive-vs-mauto-vs-sentronic-m-sentinels--clamps)
  - [6.3 Disassembled `0x020B60` Bitwise-NOT 32-Bit BE Tail Checksum (`0x07FFE0..0x07FFFF`)](#63-disassembled-0x020b60-bitwise-not-32-bit-be-tail-checksum-0x07ffe00x07ffff)
  - [6.4 Module-03 `.gbf` (`0x06FFEC`, `$36 00`) SPS Flash Protocol](#64-module-03-gbf-0x06ffec-36-00-sps-flash-protocol)
- [7. Verified GMLAN Diagnostics (`0x7E1` & `0x7E2`)](#7-verified-gmlan-diagnostics-0x7e1--0x7e2)
  - [7.1 Verified `$1A` / Mode `$01` Live-Data PIDs (`24` Entries)](#71-verified-1a--mode-01-live-data-pids-24-entries)
  - [7.2 Verified `$AE` (`DeviceControl`) Solenoid, Lamp & Adaptation CPIDs (`15` Entries)](#72-verified-ae-devicecontrol-solenoid-lamp--adaptation-cpids-15-entries)
  - [7.3 Verified `$3B` (`THALIS`) Configuration (`1` Entry)](#73-verified-3b-thalis-configuration-1-entry)
- [8. Platform-Agnostic C99 Reference Implementation](#8-platform-agnostic-c99-reference-implementation)
- [9. Saab 9-3 (9440) Open-Source Ecosystem](#9-saab-9-3-9440-open-source-ecosystem)
- [10. Support, Legal Notice & Disclaimer](#10-support-legal-notice--disclaimer)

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 5. Behavioral State Machine & Diagnostics

- **Manual-Transmission Swap Emulation (`AUT → MAN`):** If an AW55-50SN is replaced with an F35/F40 manual gearbox without reconfiguring T8/ESP/CIM to manual configuration, emulating `0x150` (`10 ms`), `0x128` (`20 ms`, zero torque reduction), `0x320` (`100 ms`, Park/Neutral asserted when clutch depressed, `b3[0] = 0` no warning), and `0x518` (`1000 ms`, nominal ATF temp) prevents `U0101` / `U2106` missing-TCM faults and satisfies T8's cranking interlock.
- **GMLAN / OBD-II Diagnostics (`0x7E1` → `0x7E9` / `0x5E9`):**
  - `FE 01 28` on `0x101` (or `01 28` on `0x7E1`, `DisableNormalComm`) mutes periodic TX (`0x150`, `0x128`, `0x320`, `0x518`); `FE 01 20` / `01 20` (`ReturnToNormal`) resumes.
  - `0xA9` (`ReadDiagnosticInformation`, `03 A9 81 10`) streams DTCs on `0x5E9`, terminating with **`81 00 00 00 7E`** when fault-free.

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

### 5.1 Complete `SH7055` `512 KB` Flash Map, Dual Diagnostic Channels (`0x7E1` / `0x7E2`) & Normal-Mode `$23` Readback

| Region | `SH7055` Physical Address | Size | SPS Module / Source | Notes |
| :--- | :---: | :---: | :--- | :--- |
| **Resident Bootloader** | `0x000000`–`0x00FFFF` | `64 KB` | On-chip factory boot | Primary entry `0x00006300` (alt `0x00006400`) invoked on `$A5 03` (`0x04944C`) |
| **Application OS (`Module 01`)** | `0x010000`–`0x06FFFF` | `384 KB` (`393,216 B`) | `01_MOD2865_55560822AA.gbf` (`csum=0x50D1`) | `SH-2` Big-Endian real-time OS, CAN tables (`0x04DC04`/`0x04DD30`), diag (`0x04DE70`) |
| **Calibration (`Module 03`)** | **`0x070000`–`0x07FFFF`** | **`64 KB` (`65,536 B`)** | `03_MOD2866_55560820AA.gbf` (`csum=0x5687`) | Magic `0x12345678` @ `0x070000`; tail checksum table @ `0x07FFE0`–`0x07FFFF` |
| **Internal SRAM** | `0xFFFF6000`–`0xFFFFDFFF` | `32 KB` | On-chip SRAM | `0xFFFF6000`–`0xFFFFDBEF` (`31,728 B`) readable via `$23 FF xx xx` |

- **Dual Physical Diagnostic Channels (`0x7E1` & `0x7E2`):** Primary `AW55-50SN` / `AF40` endpoints respond on **`0x7E1` → `0x7E9`** (UUDT **`0x5E9`**), while alternate `TCM` software/chassis configurations bind **`0x7E2` → `0x7EA`** (UUDT **`0x5EA`**). Both expose the identical 24-PID / 15-`$AE` / 1-`$3B` diagnostic catalog.
- **Normal-Mode `$23` (`ReadMemoryByAddress`, Handler `0x01625A` → Validator `0x0171B4`):**
  - **6-Byte Request:** `[0x23, A2, A1, A0, S1, S0]` where `1 <= (S1:S0) <= 0x00FC` (`252 B` max per read; `128 B` = `0x0080` recommended).
  - **Response:** `[0x63, A2, A1, A0, Data...]` (4-byte echoed-address header). Requires **no** `$27` unlock in `55560822 AA` (`r7 = 0` read-access bypasses `$27` and permits non-destructive backup of 100% of `0x000000`–`0x07FFFF` flash, including `0x070000`–`0x07FFFF` calibration!).
- **`$27`-Gated `$AE 08 33` Shift Adaptation Reset (`0x017BBC`, CPID Table `0x04E44C`):**
  - After unlocking `$27 01` / `$27 02` with opaque algorithm **`0x032F`**, sending `03 AE 08 33 00 00 00 00` → `02 EE 08` invokes handler `0x017BBC` to zero all **`486 bytes`** of learned `AW55-50SN` clutch fill-time and pressure adaptation cells in battery-backed NVM/RAM.

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 6. `0x070000` (`64 KB`) Calibration Specification & `0x020B60` Checksum (`55560820 AA`)

### 6.1 Header Metadata, Gear Ratios, Torque Caps (`0x1ACA`) & Sentronic Floors (`0xC606` / `0xC60E`)

*(All offsets below are relative to calibration base **`0x070000`**; multi-byte integers are **Big-Endian**):*

| Offset (from `0x070000`) | Type / Size | Stock `55560820 AA` Value | Description |
| :---: | :---: | :--- | :--- |
| `0x0000` | `u32 BE` | `0x12345678` | Calibration partition magic word |
| `0x003C` / `0x004C` / `0x005C` | `3 × 16 B` ASCII | `"55353878"` / `"55560822"` / `"55560820"` | Space-padded HW PN, required OS PN (`$1A C2` gate!), and Cal PN (`0x0076` = `"AA"`) |
| `0x15AC` & `0x15C0` | `8×u16` & `u16` |Fwd `1..5`: `[4657, 3033, 1982, 1341, 1018]`, FD `2440` | Gear ratios `×1000` (`4.657..1.018`) & final drive `×1000` (`2.440`); **`20.6186 N_out = 1.0 km/h`** (`33.1820 N_out = 1.0 mph`) |
| **`0x1ACA`** | `8 × u16 BE` | `0.1 Nm / LSB` (`e.g. 3500 = 350.0 Nm`) | **Per-Gear Input Torque Limiters** (`0x1ACA[1..3]` low gears, `0x1ACA[4..6]` upper gears; reported to `Trionic 8` via `0x128` / `0x150`) |
| **`0xC606` & `0xC60E`** | `2 × (4 × u16 BE)` | A: `[265, 605, 685, 1159]`, B: `[165, 390, 550, 969]` | **Sentronic (`M` `+/-`) Minimum Upshift Floors** (`1→2`, `2→3`, `3→4`, `4→5` in `N_out` RPM) |

### 6.2 `0x48`-Byte 17-Point Shift & TCC Curve Layout, `SportDrive` vs. `MAUTO` vs. Sentronic `M`, Sentinels & Clamps

- **72-Byte (`0x48`) Curve Record:** Up to **`17` `(uint16_t X_q8_8, uint16_t Y_nout)`** Big-Endian point pairs followed by terminator **`(0xFF00, 0xFFFF)`** (`X_q8_8` = normalized accelerator pedal position `< 0xFF00`; `Y_nout` = target output-shaft RPM `N_out`).
- **Disabled Curve Sentinels (`Y_nout >= 5200`):** Points with stock `Y_nout >= 5200` (such as `5256 = 0x1488` or `5300 = 0x14B4`, e.g., inhibited `G1`/`G2` TCC lockup) mean **"never shift / never lock"** and must **never** be scaled down into the active `< 5150` operating band!
- **Shift Schedule Families (`8 × 0x48 = 0x240 B` each: `+0x000` `1→2`, `+0x048` `2→3`, `+0x090` `3→4`, `+0x0D8` `4→5`, `+0x120` `5→4`, `+0x168` `4→3`, `+0x1B0` `3→2`, `+0x1F8` `2→1`):**
  - **`0x94C4` & `0x9DC4`:** Normal `D` Drive primary & alternate cruise schedules (plus optional aux families `0x9284`, `0x9704`, `0x9944` Winter, `0x9B84` Grade, `0xAF5E`, `0xB19E`).
  - **`0xA004`, `0xA244`, `0xA484`, `0xA6C4` — `SportDrive` vs. `MAUTO` vs. Sentronic `M` Distinction:**
    - **`SportDrive` / Dynamic `D` (`0xA004..0xA6C4`):** Automatic high-aggressiveness / rapid-throttle-rate shift schedules active in `D` (or `SPORT` button on equipped calibrations).
    - **`MAUTO` (Automatic Protective Upshift/Kickdown inside `M`):** Boundary schedule governing automatic redline upshift or stall-prevention downshift when the driver leaves the lever in the `M` gate without tipping `+`/`-`.
    - **True Sentronic Manual (`M` `+` / `-`):** Driver-commanded `0x2F0` (`0x04` / `0x02`) paddle/lever shifts, gated strictly by the minimum `N_out` upshift floors at **`0xC606` / `0xC60E`** and over-rev downshift protection.
- **TCC Lock/Unlock Schedule Families (`10 × 0x48 = 0x2D0 B`: `+0x000..+0x120` `G1..G5` Lock, `+0x168..+0x288` `G1..G5` Unlock):** Primary family at **`0x6534`** (auxiliary thermal/warmup families at `0x6804`, `0x76A4`, `0x7974`, `0x7C44`, `0x7F14`, `0x81E4`).
- **4 Mandatory Calibration Safety & Hysteresis Clamps:**
  1. **Pedal Monotonicity:** `Y[i] >= Y[i-1]` across increasing pedal `X[i]` within every active curve.
  2. **Upshift Gear Separation (`>= +62 N_out` ≈ `3.0 km/h`):** `(2→3)[p] >= (1→2)[p] + 62`, `(3→4)[p] >= (2→3)[p] + 62`, `(4→5)[p] >= (3→4)[p] + 62`.
  3. **Upshift–Downshift & TCC Hysteresis:** Downshift `(G+1 → G) <= Upshift (G → G+1) - 62 N_out` (`>= 3.0 km/h` anti-hunting); TCC `Unlock <= Lock - 42 N_out` (`>= 2.0 km/h`).
  4. **Mechanical Redline Ceiling:** Pre-shift engine RPM `N_out * ratio[G] * 2.440 <= 6,500 RPM` hard cap (and active `Y_nout <= 5,150` below `5,200` sentinel band).

### 6.3 Disassembled `0x020B60` Bitwise-NOT 32-Bit BE Tail Checksum (`0x07FFE0..0x07FFFF`)

At boot and after SPS programming, `SH7055` OS routine **`0x020B60`** reads the tail descriptor table at **`0x07FFE0`–`0x07FFFF`** (`count = 2` regions; `Region 0` covers `0x070000`–`0x07FFFF` with its 32-bit Big-Endian target checksum stored at **`csum0 = 0x07FFF4`**):
- Routine `0x020B60` sums **`~word32_be(addr)`** (the 32-bit bitwise complement of every aligned 4-byte Big-Endian word) across `0x070000`–`0x07FFFF`, **skipping `0x07FFE0`–`0x07FFF8`** while **including `0x07FFFC`**!
- **OS-Free Modular Delta Formula:** Even if Region 0 spans adjacent flash or you only hold the `64 KB` calibration slice in RAM, updating `work_cal` from a valid stock `base_cal` requires **zero access to the 384 KB OS** because for every modified word `~w_new - ~w_old == w_old - w_new (mod 2^32)`:
  `csum0_new = csum0_base + sum_{off in 0x0000..0xFFDC, 0xFFFC} (word32_be(base + off) - word32_be(work + off)) (mod 2^32)`

### 6.4 Module-03 `.gbf` (`0x06FFEC`, `$36 00`) SPS Flash Protocol

| SPS Package | Part Number | Bus & CAN IDs (`TX` / `RX`) | Diag Addr | Protocol | Chunk (B) | `$27` Algo ID | Segments (Order: Role @ Base, Size) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| `TCM_55560822AA_SPS` | **`55560822AA`** | `P-BUS` (`0x7E1` / `0x7E9`) | `0x18` | `TCM_SH7055_RESIDENT` | `2048` | **`0x032F`** | `M0` utility (`440 B`); `M1` app @ `0x010000` (`393216 B`); `M3` calibration @ `0x070000` (`65536 B`) |

1. **Functional `$A5` Entry Requirement (`0x016090`):** `TCM` checks `[0xFFFF872E] == 2` (`0x101` Functional) — physical `$A5` on `0x7E1` is rejected with `NRC 0x12`! Sequence: `0x101 [FE 01 28]` (`DisableNormalComm`) → `0x101 [FE 02 A5 01]` (`0x7E9 [01 E5]`) → `0x101 [FE 02 A5 03]` (no reply) + **`150 ms` settle** (jumps to `0x00006300` resident bootloader).
2. **Post-`$A5` `$27` Security (`0x032F`):** Unlock `$27 01` / `$27 02` on `0x7E1` → `0x7E9` using opaque algorithm **`0x032F`**.
3. **5-Byte `$34` Erase/Prep:** Send `05 34 00 01 00 00 00 00` (`dfi = 0x00`, 3-byte size `0x010000 = 65,536 B`; wait for `0x74` across `0x7F 34 78` pending frames).
4. **`$36 00` Stream from `0x06FFEC` (`00_MOD1219` `F1 = 06 FF EC 00`):**
   - **Packet #1 (`20 B` Module-03 GBF Header @ `0x06FFEC = 0x070000 - 0x14`):** `[0x36, 0x00, 0x06, 0xFF, 0xEC, <20-byte GBF header>]` → `0x76`.
   - **Data Packets (`0x070000`–`0x07FFFF`):** `[0x36, 0x00, A2, A1, A0, <payload>]` advancing 24-bit address by payload length (`32 × 2,048 B` chunks = `2,053 B` PDU per `00_MOD1219` `max_msg_bytes = 0x0805`, or `2,047 B` chunks when constrained to a `2,052 B` host ISO-TP buffer; neither `$36 80` nor `$37` is used).
5. **Metadata & Reboot:** Write `$3B $98` (`10 B` serial) & `$3B $99` (`4 B` BCD date), then issue `$20` (`ReturnToNormalMode`).

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 7. Verified GMLAN Diagnostics (`0x7E1` & `0x7E2`)

### 7.1 Verified `$1A` / Mode `$01` Live-Data PIDs (`24` Entries)

| Service | DID / PID | Parameter Name | Byte.Bit | Width (b) | Sign | Scaling / Decode | Unit |
| :---: | :---: | :--- | :---: | :---: | :---: | :--- | :---: |
| `0x1A` | **`0x90`** | Vehicle Identification Number (VIN) | `0.0` | `136` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x97`** | System Name / Engine Type | `0.0` | `128` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0xC1`** | Hardware Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCB`** | End Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xC2`** | Software Module Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCC`** | Base Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xDB`** | Calibration Alpha Code | `0.0` | `16` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x99`** | Programming Date | `0.0` | `32` | `U` | `bcd_date` | — |
| `0x1A` | **`0x98`** | Repair Shop / Tester Serial | `0.0` | `80` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x9A`** | Diagnostic Data / State | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xB0`** | ECU GMLAN Diagnostic Address | `0.0` | `8` | `U` | `hex` | — |
| `0x01` | **`0x01`** | TCM MIL Request Status | `0.7` | `1` | `U` | `enum` | — |
| `0x01` | **`0x01`** | TCM Emission DTC Count | `0.0` | `7` | `U` | `x` | — |
| `0x1A` | **`0x79`** | TCM System Status Byte ($79) | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x7B`** | TCM Shift Calibration Block ($7B) | `0.0` | `80` | `U` | `hex` | — |
| `0x1A` | **`0x7D`** | TCM Hardware Variant ($7D) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xC3`** | TCM Aux Software Part Number ($C3) | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xD1`** | TCM Software Version 1 ($D1) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xD2`** | TCM Software Version 2 ($D2) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xD3`** | TCM Software Version 3 ($D3) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xB9`** | TCM Brake System ($B9) | `1.0` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x92`** | ECU Supplier Code ($92) | `0.0` | `72` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0xB2`** | ECU Manufacturing Data ($B2) | `0.0` | `40` | `U` | `hex` | — |
| `0x1A` | **`0xDC`** | Base Calibration Alpha Code ($DC) | `0.0` | `16` | `U` | ASCII / Hex string | — |

### 7.2 Verified `$AE` (`DeviceControl`) Solenoid, Lamp & Adaptation CPIDs (`15` Entries)

| CPID | Actuator / Control Function | `param_len` | Activate Bytes | Release Bytes | Session | `$27` Gate | `0x3E` Keep-Alive |
| :---: | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **`0x01`** | TCM AW55 Shift Solenoid S1 | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x01`** | TCM AW55 Shift Solenoid S2 | `1` | `0x02` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x01`** | TCM AW55 Shift Solenoid S3 | `1` | `0x04` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x01`** | TCM AW55 Shift Solenoid S4 | `1` | `0x08` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x01`** | TCM AW55 Shift Solenoid S5 | `1` | `0x10` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | TCM AW55 Line Pressure SLT (500 mA) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x03`** | TCM AW55 TCC Lock-Up SLU (500 mA) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x04`** | TCM AW55 Shift Pressure SLS (500 mA) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x08`** | TCM Reset Transmission Shift Adaptations | `1` | `0x33` | `0x00` | `0x10:0x02` | **Yes** | `2000 ms` |
| **`0x11`** | TCM AF40-6 Line Pressure SLT (500 mA) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x12`** | TCM AF40-6 TCC Lock-Up SLU (500 mA) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x13`** | TCM AF40-6 Clutch Solenoid SLC1 (500 mA) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x14`** | TCM AF40-6 Clutch Solenoid SLC2 (500 mA) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x15`** | TCM AF40-6 Clutch Solenoid SLC3 (500 mA) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x16`** | TCM AF40-6 Brake Solenoid SLB1 (500 mA) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |

### 7.3 Verified `$3B` (`THALIS`) Configuration (`1` Entry)

| DID | Len (B) | Byte | Mask (`Shift`) | Configuration Parameter | Encoded Option Values | Session | `$27` Gate |
| :---: | :---: | :---: | :---: | :--- | :--- | :---: | :---: |
| **`0xB9`** | `2` | `1` | `0x01` (`>>0`) | TCM Brake System | `0x00` = ESP / TCS - ABS-M, `0x01` = ESP+ | `0x10:0x02` | No |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 8. Platform-Agnostic C99 Reference Implementation

See also [`include/open_tcm.h`](include/open_tcm.h) for the standalone C99 header including `tcm_recalc_cal64k_csum0_delta()`.

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TCM_CAL_SIZE_BYTES      0x10000u
#define TCM_CAL_CSUM0_OFF       0xFFF4u
#define TCM_CAL_GBF_WIRE_ADDR   0x06FFECu

static inline uint32_t tcm_get_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  | (uint32_t)p[3];
}

static inline void tcm_put_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)(v & 0xFFu);
}

/* Exact OS-free SH7055 0x020B60 (~word32_be) modular delta checksum updater for 64 KB Module-03 cal */
static inline uint32_t tcm_recalc_cal64k_csum0_delta(const uint8_t base_cal[65536],
                                                     uint8_t work_cal[65536]) {
    uint32_t acc = tcm_get_be32(&base_cal[TCM_CAL_CSUM0_OFF]);
    for (size_t off = 0u; off < 0xFFE0u; off += 4u) {
        acc += (tcm_get_be32(&base_cal[off]) - tcm_get_be32(&work_cal[off]));
    }
    /* 0xFFE0..0xFFF8 skipped by 0x020B60; 0xFFFC included */
    acc += (tcm_get_be32(&base_cal[0xFFFCu]) - tcm_get_be32(&work_cal[0xFFFCu]));
    tcm_put_be32(&work_cal[TCM_CAL_CSUM0_OFF], acc);
    return acc;
}
```

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 9. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite (27 public repositories):

| Repository | Target Module / Specification | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | Master Vehicle Network & Diagnostic Guide | P + I + O + HPD | Topology, Tech 2 / CANdi architecture, GMLAN timing, `$27` flow & full CAN signal matrix |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `0x310` customization, `0x535` fuel & Virtual O-Bus coexistence |
| **[`openSID`](https://github.com/jbsanderson92/openSID)** | Saab Information Display (`SID` / `SID-HPD`) | I-Bus + HPD | Pre-MOST `0x241` I-Bus SID & `115.2 kbps` differential UART `SID-HPD` display protocol |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | P/I gateway, `M16C` 3-bank CRC, `93LC66A` NVM architecture, SAS `0x130` & stalks |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 Engine Control Module (`55569581`) | P-Bus | Dual-`MC68332` T8 telemetry, `0x301` boost, `$23` SRAM / Mode `$01` polling & `$AE` CPIDs |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` / `AF40` TCM (`55560822 AA`) | P-Bus | *(This repository)* `SH7055` 512 KB map, `0x070000` shift/TCC calibration spec, `0x020B60` checksum & Module-03 flash |
| **[`openTCS`](https://github.com/jbsanderson92/openTCS)** | ABS / TCS / ESP Stability Module (`0x243`) | P-Bus | `0x280` wheel speeds, `0x380`/`0x091` brake/ESP telemetry & `0x210`/`0x310` ESP-OFF handshake |
| **[`openEHPS`](https://github.com/jbsanderson92/openEHPS)** | Electro-Hydraulic Power Steering (`0x244`) | P-Bus | Vehicle-speed & steering-angle pump current/RPM regulation & 15 `$1A` DIDs |
| **[`openAHL`](https://github.com/jbsanderson92/openAHL)** | Automatic Headlamp Leveling / AFL (`0x249`) | P-Bus | Bi-Xenon axle height & steering swivel telemetry, `CPID 0x01` (`0x0102` release) & `$3B` coding |
| **[`openRDCM`](https://github.com/jbsanderson92/openRDCM)** | Haldex XWD Rear Diff & `SCM` (`0x24F` / `0x7E3`) | P-Bus | XWD clutch / eLSD hydraulic pressure telemetry, 17+17 `$1A` DIDs & `$3B` coding |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I + P | Exterior lamps `0x300`, blink master `0x211`, RTC `0x520`, active-low `0xFF` `$AE` release & 20 `$3B` |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | Cluster gauges, odometer `0x450`, `0x535` `2.6 mL/tick` fuel integration, 8 `$AE` & 67 `$3B` |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | Front lamps `0x370`, 4-stage `78K0` output pipeline, 20 `$AE` (`$AE F0` reset) & 13 `$3B` |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake `0x380`, `PROFET` PWM banks, 22 `$AE` (`$AE F0` reset) & 4 `$3B` |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | `0x310` `DLC=7` getters, auto heated-seat engine (`0x070` SRS), `0x400`/`0x545` & 63-entry `$AE` table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master window/mirror/lock arbitration `0x320`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger window/curb-mirror/lock status `0x330`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openRDM`](https://github.com/jbsanderson92/openRDM)** | Rear Left & Right Door Modules (`0x24A` / `0x24B`) | I-Bus | `RLDM` (`0x340`) & `RRDM` (`0x350`) anti-pinch window/lock nodes, 31/30 DIDs & 6 `$AE` CPIDs |
| **[`openDSM`](https://github.com/jbsanderson92/openDSM)** | Driver & Passenger Seat Modules (`0x244` / `0x25A`) | I-Bus | Memory/power seat hall positioning, `AC3=0x20` 2-byte `$34` SPS quirk & 10 `$AE` motor CPIDs |
| **[`openSPA`](https://github.com/jbsanderson92/openSPA)** | Saab Parking Assistance (`12782474 AA`) | I-Bus | HCS12 `rd34_size=0`/`td36_sub=0x00` GBF stream, `0x500`/`0x183` distance/chime & `$AE` actuators |
| **[`openACM`](https://github.com/jbsanderson92/openACM)** | Airbag / Sensing & Diagnostic Module (`0x257`) | I-Bus | `0x070` SRS telltale & `b0[5]` passenger occupancy, 36 squib/sensor DIDs & 52 `$3B` `THALIS` configs |
| **[`openSRM`](https://github.com/jbsanderson92/openSRM)** | Sunroof Module (`12755983 EA`, `0x24D`) | I-Bus | `0x470` roof position/comfort-close broadcast, 28 `$1A` DIDs, 5 `$AE` CPIDs & HCS12 SPS map |
| **[`openSTC`](https://github.com/jbsanderson92/openSTC)** | Convertible Soft-Top Controller (`0x24E`) | I-Bus | Hydraulic pump/tonneau/bow latch state machine, 20 `$1A` DIDs, 2 `$AE` CPIDs & 7 `$3B` configs |
| **[`openTPMM`](https://github.com/jbsanderson92/openTPMM)** | Tire Pressure Monitoring Module (`0x25F`) | I-Bus | `0x530` 4-corner RF sensor ID/pressure/temp/battery telemetry, 24 `$1A` DIDs & 9 `$3B` placard configs |
| **[`openSLM`](https://github.com/jbsanderson92/openSLM)** | Shift Lock / Selector Lever Module (`0x25C`) | I-Bus | `0x230` PRNDM & Sentronic `M`/`+`/`-` gate broadcast, key/shift-lock solenoids & 2 `$AE` CPIDs |
| **[`openEHU`](https://github.com/jbsanderson92/openEHU)** | Entertainment Head Unit & Telematics (`0x258`+) | I-Bus + O-Bus | MY07+ `EHU` (`0x258`), `UHP` (`0x259`), `SDAR` (`0x253`), `OnStar` (`0x24D`/`0x25D`) & MOST coexistence |
| **[`openAHM`](https://github.com/jbsanderson92/openAHM)** | Additional / Parking Heater Module (`0x25E`) | I-Bus | Fuel-fired combustion fan/glow-pin/metering-pump/coolant-pump telemetry, ACC wake & 15 `$1A` DIDs |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 10. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **License:** Released under the **[MIT License](LICENSE)** — free to use, study, modify, and redistribute with attribution.
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, seed-to-key algorithms, and immobilizer access-control secrets are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `TIS2000`, `GlobalTIS`, `Trionic`, `Aisin`, `Haldex`, `Valeo`, `Delphi`, `Bosch`, `Lear`, `Continental`, `Hella`, `Webasto`, `Eberspächer`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/restraint/brake regulations, and off-road or bench validation before operation. Always verify wiring, shift-lock interlocks, checksum validity, and vehicle stability before operating modified drivetrain hardware.
