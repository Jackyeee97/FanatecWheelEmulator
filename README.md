# CustomFanatecWheelEmulator
Custom Arduino-based emulator for Fanatec steering wheels, enabling full compatibility for DIY wheels and FFB. It handles Hall sensors, buttons, and encoders, replicates Fanatec protocols.

⚠️ **WARNING**: Only the code in the `test/` folder has been tested and verified working. Code in other folders is under development.

## Hardware Components

### Microcontroller
- **Arduino Nano** (ATmega328P)
  - SPI communication with Fanatec wheelbase
  - 250000 baud for Serial Monitor

### Power Supply
- **DC-DC Boost Converter** (3.3V to 5V)
  - Converts Fanatec wheelbase 3.3V power to Arduino 5V
  - Required for proper Arduino operation

### Quick Release System
- **[Simucube QR2](https://simube.com/products/qr2?variant=42263577821267)** - Quick release adapter
- **[Male 12-Pin Adapter Cable](https://simube.com/products/male-12-pin-part-for-fanatec-wheels)** - For Fanatec wheel connection

### Connectors
- **JST-SM Connectors** 
  - Easy plug-in/detach system for:
    - Paddle shifters
    - Clutch paddles
    - Button matrix
  - Allows modular component connection to Arduino

### Shifters/clutch Cube Controls
 ## change the chip because i wasnt able to read them
 ## so i desolder them and replaced with easy 49E Analogic Hall sensor
 https://www.cubecontrols.com/product/shifter-upgrade/
 https://www.cubecontrols.com/product/universal-clutches/

- **4x Analogic Hall Sensor ** (shifter/clutch)
  shifter
  - Pin A0: Left paddle
  - Pin A1: Right paddle
  - Activation threshold: 512 (configurable)
  - Range: 0-1

  clutch
  - Pin A2: Left clutch
  - Pin A3: Right clutch
  - Range: 0-100
  
### Button Matrix
- **2x2 Matrix** (4 buttons total)
  - Rows: Pin D5, D6
  - Columns: Pin D7, D8
  - Configuration with internal pull-up

### SPI Connection
- **CS (Chip Select)**: Pin D2 and D10 (connected together)
- **MOSI**: Pin D11
- **MISO**: Pin D12
- **SCK**: Pin D13

### Display (Optional)
- **TM1637 4-digit 7-segment**
  - CLK: Pin D0
  - DIO: Pin D1
  - Brightness: 0-7 (configurable)

## Based On

This project is based on the work of:
- **[Fanatec-Wheel-Barebone-Emulator] (https://github.com/StuyoP/Fanatec-Wheel-Barebone-Emulator )** by StuyoP
  - Fanatec SPI protocol implementation
  - CRC8 packet validation
  - ClubSport wheel support

Special thanks to the original developers for reverse engineering the Fanatec protocol.

## Project Structure

```
CustomFanatecWheelEmulator/
├── test/           # Tested and working code ✓
├── arduino/        # Arduino development sketches
├── codice_completo/# Complete code (in development)
├── code/           # Previous versions
└── pictures/       # Schematics and project photos
```

## Features

- ✅ **ClubSport Porsche 918 RSR** protocol emulation
- ✅ Support for **2 shifters** with Hall sensors
- ✅ Support for **2 analog clutches** (0-100%)
- ✅ **2x2 button matrix** (expandable)
- ✅ SPI communication with CRC8
- ✅ Optional alphanumeric display
- ✅ Debug via Serial Monitor

## Installation

1. Clone the repository
2. Open the file in the `test/` folder with Arduino IDE
3. Select board: **Arduino Nano/Uno**
4. Select correct serial port
5. Upload the code to Arduino

## Configuration

### Modify Hall Sensor threshold
```cpp
#define HALL_THRESHOLD 512  // Modify this value (0-1023)
```

### Modify button matrix pins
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

## Debug

Available commands via Serial Monitor (250000 baud):
- `i` - Print MOSI buffer (incoming data)
- `o` - Print MISO buffer (outgoing data)
- `d` - Show alphanumeric display
- `A-J` - Select button byte
- `1-8` - Toggle bit in selected byte

## Future Updates

- 🔄 Test the complete system with all components integrated
- 🔄 Design and create a custom PCB for cleaner assembly
- 🔄 Improve cable management and reduce wiring complexity
- 🔄 Add more button matrix configurations

## License

This project is released under open source license. See the original repository for details.





