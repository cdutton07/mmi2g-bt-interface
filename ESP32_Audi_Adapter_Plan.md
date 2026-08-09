# ESP32 Bluetooth & iPod Emulation Adapter for Audi MMI 2G

## Project Overview
This project transforms an ESP32-devkit into a seamless Bluetooth adapter for a 2008 Audi Q7 equipped with the MMI 2G system. It leverages the car's existing AMI-to-30-pin iPod interface. The adapter performs two main functions: 
1. **Audio Pipeline:** Receives Bluetooth audio via A2DP, decodes it, and sends it via I2S to an external DAC for high-quality analog injection into the car.
2. **Control Protocol:** Masquerades as an iPod by emulating the Apple Accessory Protocol (AAP) over UART, translating steering wheel controls to Bluetooth AVRCP commands.

## Hardware Requirements
*   **Microcontroller:** ESP32-devkit
*   **DAC:** PCM5102A I2S DAC (crucial for clean audio; internal ESP32 DACs are insufficient)
*   **Cable:** Audi AMI-to-30-pin iPod cable (spliced or using a breakout board)
*   **Power:** 12V to 5V Buck Converter (tied to a switched 12V automotive source)
*   **Resistor:** 500kΩ resistor (for accessory detection)

## Wiring Configuration

### 1. Data/Serial Pathway (ESP32 UART to 30-Pin)
This connection handles the AAP handshake, metadata, and steering wheel inputs. Operates at 3.3V TTL (19200 baud, 8N1).
*   **Pin 11 (Serial GND):** Connect to ESP32 GND
*   **Pin 12 (iPod TX):** Connect to ESP32 TX (e.g., `Serial2` mapped to GPIO17)
*   **Pin 13 (iPod RX):** Connect to ESP32 RX
*   **Pin 21 (Accessory Detect):** Connect to GND via 500kΩ resistor

### 2. Audio Pathway (DAC to 30-Pin)
This connection handles pure analog audio.
*   **ESP32 to DAC:** Wire I2S lines (BCLK, LRCK, DIN) from ESP32 to the PCM5102A.
*   **DAC to 30-Pin:** 
    *   **Pin 2 (Audio GND):** Connect to DAC Audio Ground
    *   **Pin 3 (Right Audio):** Connect to DAC R-Out
    *   **Pin 4 (Left Audio):** Connect to DAC L-Out

## Software Architecture

### 1. Bluetooth Audio & Output
*   **Library:** Use `ESP32-A2DP` by pschatzmann.
*   **Functionality:** Handles A2DP connection, receives audio from the phone, and streams it out over I2S to the PCM5102A.

### 2. iPod Emulation (AAP over UART)
*   **Handshake/Initialization:** Implement a state machine to acknowledge Mode 0 (General) and Mode 4 (Advanced Remote) commands from the Audi MMI to prevent "Device not recognized" errors. 
*   **Control Interception:** Continuously parse incoming serial packets for `0xFF 0x55` headers. When a Mode 2 (Simple Remote) command (like "Next Track") is received from a steering wheel button press, trigger the corresponding AVRCP command in the A2DP library (e.g., `a2dp_sink.next()`).

## Development Notes & References
*   The AAP is a closed protocol. To correctly implement the MMI handshake and checksum logic, refer to open-source iPod emulation projects such as **PodEmu** (Android/Java) or **pyPodControl** (Python) for exact byte sequences.
