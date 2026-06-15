# CustomFanatecWheelEmulator

Custom Arduino-based emulator for Fanatec steering wheels, intended as a base for DIY sim-racing wheels with Hall sensors, buttons, paddle shifters, analog clutches and future display support.

The integrated firmware emulates a ClubSport Porsche 918 RSR-style packet over SPI and keeps the current Fanatec/SPI logic in `code/final/final.ino`.

## Current project status

⚠️ **Important:** this repository is still a prototype.

- `code/test/` is the safest and most verified part of the repository. These sketches are focused hardware tests for Hall sensors and the 2x2 button matrix.
- `code/final/final.ino` is the integrated prototype firmware. It combines Fanatec/SPI communication, CRC8, button matrix scanning, Hall paddle input, Hall clutch reads and optional display/debug helpers.
- The analog clutches on A2/A3 are currently read and printed as 0-100% values, but they are **not yet mapped into the Fanatec protocol packet**.
- Nextion/TJC display support is **not implemented yet**.
- TM1637 support exists as optional code, but it is disabled by default because `HAS_TM1637_DISPLAY` is commented out.
- This cleanup adds build/documentation support only; it does not change firmware behavior, pins, thresholds, input mapping or `returnData` contents.

## Repository structure

```text
CustomFanatecWheelEmulator/
├── code/
│   ├── final/
│   │   └── final.ino              # Integrated prototype firmware
│   └── test/
│       ├── hall_sensor_0_1.ino    # Hall sensor threshold test, 0/1 output
│       ├── hall_sensor_0_100.ino  # Hall sensor calibration test, 0-100% output
│       └── matrix_button.ino      # 2x2 button matrix test
├── docs/
│   ├── BUILD_GUIDE.md             # Italian build guide
│   └── PROJECT_AUDIT.md           # Italian project audit
├── pictures/                      # Hardware/reference photos
├── platformio.ini                 # PlatformIO build configuration
└── README.md
```

## Hardware components

### Microcontroller

- **Arduino Nano** with ATmega328P.
- SPI communication with the Fanatec wheelbase.
- Serial Monitor speed in the integrated firmware: **250000 baud**.

### Power supply

- **DC-DC boost converter** from 3.3V to 5V.
- Converts Fanatec wheelbase 3.3V power to Arduino 5V.
- Before adding external displays such as Nextion/TJC, verify the available current budget and power stability under load.

### Quick release / connector concept

- The original project notes reference QR and adapter hardware, including Simucube/Fanatec-related parts, but mechanical/electrical compatibility must be verified before relying on any specific combination.
- JST-SM connectors are useful for detachable paddle, clutch and button-matrix wiring.

### Shifters and clutches

The project notes mention Cube Controls shifter/clutch parts modified with 49E analog Hall sensors.

- Shifter/paddle Hall sensors:
  - A0: left paddle.
  - A1: right paddle.
  - Activation threshold: `512`.
  - Firmware output: 0/1 state.
- Clutch Hall sensors:
  - A2: left clutch.
  - A3: right clutch.
  - Firmware readout: 0-100% debug value.
  - Current limitation: values are not yet sent in the Fanatec protocol packet.

### Button matrix

- 2x2 matrix, 4 buttons total.
- Rows: D5, D6.
- Columns: D7, D8.
- Uses internal pull-up on columns.

### SPI connection

- CS / Chip Select: D2 and D10 connected together.
- MOSI: D11.
- MISO: D12.
- SCK: D13.

### Display status

- TM1637 4-digit 7-segment display is optional and disabled by default.
- If enabled in firmware:
  - CLK: D0.
  - DIO: D1.
  - Brightness: configurable in the sketch.
- D0/D1 are also the Arduino hardware serial pins, so using TM1637 there can interfere with upload/debug workflows.
- Nextion/TJC is planned as a possible future feature but is not present in the code today.
- A future Nextion/TJC integration should avoid D0/D1 on Arduino Nano if you want to keep hardware Serial available for debug and upload workflows.

## Based on

This project is based on the work of:

- [Fanatec-Wheel-Barebone-Emulator](https://github.com/StuyoP/Fanatec-Wheel-Barebone-Emulator) by StuyoP
  - Fanatec SPI protocol implementation.
  - CRC8 packet validation.
  - ClubSport wheel support.

Special thanks to the original developers for reverse engineering the Fanatec protocol.

## Features

- ClubSport Porsche 918 RSR-style protocol emulation.
- SPI communication with CRC8.
- 2 Hall-sensor paddle inputs.
- 2 analog Hall clutch reads for debug/calibration.
- 2x2 button matrix.
- Optional TM1637 display code, disabled by default.
- Serial Monitor debug helpers.

## Build with Arduino IDE

### Integrated prototype firmware

1. Install the Arduino IDE.
2. Open `code/final/final.ino`.
3. Select board: **Arduino Nano**.
4. Select processor/bootloader matching your board. Many Nano clones require **ATmega328P (Old Bootloader)**.
5. Select the correct serial port.
6. Keep `HAS_TM1637_DISPLAY` commented out unless you have installed a compatible `TM1637Display` library and wired the display.
7. Click **Verify** to compile, then **Upload** when connected to the board.

### Hardware test sketches

Open one sketch from `code/test/` in the Arduino IDE and upload it independently:

- `code/test/hall_sensor_0_1.ino` for threshold/on-off Hall testing.
- `code/test/hall_sensor_0_100.ino` for analog Hall calibration.
- `code/test/matrix_button.ino` for 2x2 button matrix testing.

The test sketches use **115200 baud** for Serial Monitor.

## Build with PlatformIO

A basic `platformio.ini` is included for the integrated firmware.

```bash
pio run
```

or, equivalently:

```bash
platformio run
```

The PlatformIO configuration uses:

- platform: `atmelavr`.
- board: `nanoatmega328`.
- framework: `arduino`.
- source directory: `code/final`.
- monitor speed: `250000`.

Upload with:

```bash
pio run --target upload
```

Open Serial Monitor with:

```bash
pio device monitor --baud 250000
```

## Configuration notes

### Hall sensor threshold

```cpp
#define HALL_THRESHOLD 512  // Modify this value (0-1023)
```

### Button matrix pins

```cpp
uint8_t rowPins[MATRIX_ROWS] = {5, 6};
uint8_t colPins[MATRIX_COLS] = {7, 8};
```

### Button to Fanatec bit mapping

```cpp
uint8_t buttonBits[MATRIX_ROWS][MATRIX_COLS] = {
  {1, 2},   // Row 1
  {3, 4}    // Row 2
};
```

## Debug commands

Available commands via Serial Monitor at **250000 baud** in `code/final/final.ino`:

- `i` - Print MOSI buffer, incoming data.
- `o` - Print MISO buffer, outgoing data.
- `d` - Show alphanumeric display data.
- `A-J` - Select button byte.
- `1-8` - Toggle bit in selected byte.

## Documentation

- `docs/PROJECT_AUDIT.md` contains the initial Italian project audit.
- `docs/BUILD_GUIDE.md` contains Italian build notes for Arduino IDE and PlatformIO.

## Future updates

- Test the complete integrated firmware with all components connected.
- Add a reproducible hardware validation checklist.
- Improve input calibration, debounce and Hall hysteresis in small, tested steps.
- Investigate how to map analog clutches into the Fanatec protocol, if supported by the emulated profile.
- Add Nextion/TJC support only after the current firmware baseline is stable.
- Design a custom PCB after the pinout is validated.

## License

No clear `LICENSE` file is currently present in this repository. Before reuse, redistribution, or commercial use, verify the licensing terms in the original upstream repository and any referenced third-party projects.
