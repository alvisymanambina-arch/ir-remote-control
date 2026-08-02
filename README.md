# 📺 Universal IR Remote Control System

A multi-platform **infrared (IR) universal remote control system** built with PIC microcontrollers, Arduino, ESP32, and an Android app. It supports **NEC** and **SONY** IR protocols and can control TVs, set-top boxes, DVD players, and other IR-controlled appliances.

The system allows you to use your Android smartphone as a remote control via **Wi-Fi (HTTP / WebSocket)** or **Bluetooth**, with the ESP32 acting as a Wi-Fi gateway that bridges the phone to the IR hardware.

---

## 📸 Screenshots

### Android Remote Control App
| Screen 1 | Screen 2 | Screen 3 |
|:--------:|:--------:|:--------:|
| ![App Screenshot 1](docs/images/app_screenshot_1.jpeg) | ![App Screenshot 2](docs/images/app_screenshot_2.jpeg) | ![App Screenshot 3](docs/images/app_screenshot_3.jpeg) |

### Hardware Setup
| Setup 1 | Setup 2 |
|:-------:|:-------:|
| ![Hardware Setup 1](docs/images/hardware_setup_1.jpeg) | ![Hardware Setup 2](docs/images/hardware_setup_2.png) |

---

## 🏗️ Architecture

```
┌──────────────────────┐
│   Android App        │
│   (Java / XML UI)    │
└─────────┬────────────┘
          │
          │  Wi-Fi (HTTP GET / WebSocket)  or  Bluetooth (RFCOMM)
          ▼
┌──────────────────────┐
│   ESP32 Gateway      │
│   - Access Point     │
│   - HTTP Server :80  │
│   - WebSocket :81    │
└─────────┬────────────┘
          │
          │  Serial UART (115200 baud, TX=GPIO16, RX=GPIO17)
          ▼
┌──────────────────────┐       38/40 kHz IR Signal
│   IR Sender          │ ──────────────────────────▶  TV / Appliance
│   (PIC18F4550)       │
│   or Arduino          │
└──────────────────────┘


┌──────────────────────┐       IR Signal (from any remote)
│   IR Receiver        │ ◀──────────────────────────  Any IR Remote
│   (PIC16F877A)       │
│   or Arduino          │
└──────────────────────┘
```

---

## 📁 Project Structure

```
System telecommande IRrmonte/
├── 16F877A_IRrecev/       # IR Receiver — PIC16F877A (CCS C)
│   ├── mainP.c            # Main receiver logic
│   ├── mainP.h            # PIC16F877A config, Arduino-compat macros, Timer1 micros()
│   └── Universal_IR.h     # Shared IR protocol library (NEC + SONY decode)
│
├── 18F4550_IRsend/        # IR Sender — PIC18F4550 (CCS C)
│   ├── mainP2.c           # Serial command parser + IR transmission
│   ├── mainP2.h           # PIC18F4550 config, Arduino-compat macros
│   └── Universal_IR.h     # Shared IR protocol library (NEC + SONY encode)
│
├── Ard_Univer_recev/      # IR Receiver — Arduino (C++ / Arduino IDE)
│   ├── Ard_Univer_recev.ino
│   └── Universal_IR.h     # Older variant of the IR library
│
├── ESP/                    # Wi-Fi Gateway — ESP32 (Arduino IDE)
│   └── ESP.ino            # Access Point + HTTP + WebSocket + Serial2 bridge
│
└── Telecommande/           # Android App (Java)
    └── app/src/main/java/com/example/telecommande/
        ├── MainActivity.java   # Remote UI with button auto-discovery
        └── RemoteManager.java  # HTTP / WebSocket / Bluetooth / built-in IR blaster
```

---

## 🔩 Hardware Requirements

### Components
| Component | Qty | Purpose |
|-----------|-----|---------|
| PIC16F877A | 1 | IR Receiver |
| PIC18F4550 | 1 | IR Sender |
| ESP32 (DevKit) | 1 | Wi-Fi Gateway |
| Arduino (Uno/Nano/Leonardo) | 1 (optional) | Alternative receiver or sender |
| IR Receiver module (TSOP38238 / VS1838B) | 1 | Demodulates incoming 38 kHz IR |
| IR LED | 1 | Emits IR signal |
| NPN Transistor (e.g., BC547) | 1 | Drives the IR LED |
| Resistor 330Ω | 1 | IR LED current limiting |
| Resistor 1kΩ | 1 | Transistor base |
| 20 MHz Crystal + 22pF caps × 2 | 2 sets | PIC oscillator |
| Android phone (min SDK 24) | 1 | Remote control UI |

---

## 📌 Pin Mapping

### PIC16F877A — IR Receiver
| Pin | Function |
|-----|-----------|
| RB5 | IR Receiver module output |
| RA1 | Status LED (blinks on successful decode) |
| RC6 | UART TX (debug, 115200 baud) |
| RC7 | UART RX (debug, 115200 baud) |

### PIC18F4550 — IR Sender
| Pin | Function |
|-----|-----------|
| RC2 (CCP1) | IR LED (via NPN transistor, 38/40 kHz PWM carrier) |
| RC6 | UART RX (receives commands, 115200 baud) |
| RC7 | UART TX (debug, 115200 baud) |

### Arduino — IR Receiver
| Pin | Function |
|-----|-----------|
| D4 | IR Receiver module output |
| D2 | Status LED |

### ESP32 — Wi-Fi Gateway
| Pin | Function |
|-----|-----------|
| GPIO16 (TX2) | Serial2 TX → to PIC/Arduino RX |
| GPIO17 (RX2) | Serial2 RX ← from PIC/Arduino TX |

---

## ⚙️ IR Protocol Details

### NEC Protocol (38 kHz carrier)
| Symbol | Mark (µs) | Space (µs) |
|--------|-----------|------------|
| AGC burst | 9 000 | 4 500 |
| Logical 0 | 560 | 560 |
| Logical 1 | 560 | 1 690 |
| Stop bit | 560 | — |

- **Frame**: 32 bits (8-bit address + 8-bit inverted address + 8-bit command + 8-bit inverted command)
- **Repeat**: AGC burst + 9 000 µs mark + 2 250 µs space + 560 µs mark

### SONY Protocol (40 kHz carrier)
| Symbol | Mark (µs) | Space (µs) |
|--------|-----------|------------|
| Leader | 2 400 | 600 |
| Logical 0 | 600 | 600 |
| Logical 1 | 1 200 | 600 |

- **Frame**: 12 bits (LSB first), sent 3 times per button press

### Timing Tolerance
- **25%** tolerance on all mark/space measurements (`ir_match()` function)

---

## 🖥️ ESP32 Gateway Configuration

Default settings in `ESP/ESP.ino`:

| Setting | Value |
|---------|-------|
| SSID | `Remote_Control_ESP` |
| Password | `password123` |
| AP IP | `192.168.4.1` |
| HTTP endpoint | `GET /ir?code=NEC:FFA25D` |
| WebSocket port | `81` |
| Serial2 baud | `115200` (TX=GPIO16, RX=GPIO17) |

### Serial Command Format
Commands received over UART follow this format:
```
NEC:<hex_code>     e.g.  NEC:FFA25D
SONY:<hex_code>    e.g.  SONY:FF30CF
```

---

## 📱 Android App Features

- **Dark-themed TV remote UI** with Material Design styling
- **Device selector**: TV, TER, SAT, DVD
- **Number pad**: 0–9
- **Navigation**: D-pad with OK, Menu, Back, Exit, Guide
- **Media controls**: Play, Pause, Volume ±, Mute
- **Color buttons**: Red, Green, Yellow, Blue
- **3 connection methods**: Wi-Fi HTTP, Wi-Fi WebSocket, Bluetooth
- **Built-in IR blaster support**: Automatically uses phone's IR emitter if available (via `ConsumerIrManager`)
- **Min SDK**: 24 (Android 7.0) | **Target SDK**: 36

### Supported Remote Codes (NEC)

| Button | Hex Code | Button | Hex Code |
|--------|----------|--------|----------|
| Power | `FFA25D` | 6 | `FF5AA5` |
| Mute | `FFC23D` | 7 | `FF42BD` |
| 1 | `FF30CF` | 8 | `FF4AB5` |
| 2 | `FF18E7` | 9 | `FF52AD` |
| 3 | `FF7A85` | 0 | `FF6897` |
| 4 | `FF10EF` | Vol + | `FF629D` |
| 5 | `FF38C7` | Vol − | `FFA857` |
| OK | `FF02FD` | Menu | `FFE21D` |
| Play | `FF02FD` | Back | `FF22DD` |
| Pause | `FF22DD` | Exit | `FF52AD` |
| Guide | `FF4AB5` | PP | `FF629D` |

---

## 🔧 Development Tools

| Module | Compiler / IDE |
|--------|---------------|
| PIC16F877A | CCS C Compiler (PCD) |
| PIC18F4550 | CCS C Compiler (PCH) |
| Arduino | Arduino IDE (AVR) |
| ESP32 | Arduino IDE (ESP32 board package) |
| Android App | Android Studio (Java) |

---

## 🚀 Quick Start

### 1. Flash the IR Sender (PIC18F4550 or Arduino)
- Open `18F4550_IRsend/` in **CCS C** (or the Arduino version in **Arduino IDE**)
- Compile and flash the `.hex` file to the PIC18F4550 via programmer
- Connect IR LED with NPN driver circuit to the specified pin

### 2. Flash the IR Receiver (PIC16F877A or Arduino)
- Open `16F877A_IRrecev/` in **CCS C** (or `Ard_Univer_recev/` in **Arduino IDE**)
- Compile and flash
- Connect IR receiver module output to the input pin
- Connect a status LED to the output pin

### 3. Flash the ESP32 Gateway
- Open `ESP/ESP.ino` in **Arduino IDE** with the **ESP32 board package** installed
- Install required libraries: `WiFi`, `WebServer`, `WebSocketsServer`
- Select the correct ESP32 board and COM port
- Upload
- The ESP32 will create a Wi-Fi access point — connect your phone to `Remote_Control_ESP`

### 4. Install the Android App
- Open `Telecommande/` in **Android Studio**
- Sync Gradle and build the APK
- Install on your Android phone (min SDK 24)
- Connect to the ESP32's Wi-Fi network
- Select connection method (HTTP / WebSocket / Bluetooth) and press **Connect**
- Press any remote button to send IR commands

### 5. Wire the ESP32 to the IR Sender
```
ESP32 GPIO16 (TX2)  ────  PIC18F4550 RC7 (RX)
ESP32 GPIO17 (RX2)  ────  PIC18F4550 RC6 (TX)
ESP32 GND            ────  PIC18F4550 GND
```
> ⚠️ Both devices must share a common ground.

---

## 📄 Shared Library: `Universal_IR.h`

The core IR protocol library is shared across all modules. It provides:

- **Cross-platform compiler detection** (`__PCH__`, `__PCM__`, `__PCB__` for CCS C; Arduino otherwise)
- **`decodeIR()`** — Parses raw timing data and identifies NEC or SONY protocol frames
- **`sendNEC(u32 code)`** — Transmits a 32-bit NEC IR frame with 38 kHz PWM carrier (hardware PWM on PIC, bit-bang on Arduino)
- **`sendSony(u32 code, u8 bits)`** — Transmits a SONY IR frame with 40 kHz carrier
- **`ir_match(u16 measured, u16 desired)`** — Timing comparison with 25% tolerance

---

## 📝 License

This project is provided as-is for educational and personal use.

---

## 👤 Author

Built with ❤️ using PIC microcontrollers, Arduino, ESP32, and Android.
