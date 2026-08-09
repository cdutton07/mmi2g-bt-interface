# ESP32 Software Architecture Plan

## 1. Goal
Build a firmware architecture for an ESP32-based Audi MMI 2G Bluetooth adapter that:
- receives Bluetooth audio via A2DP,
- streams decoded audio to an external DAC over I2S,
- emulates enough of the iPod protocol over UART to be recognized by the Audi MMI,
- translates steering wheel and remote controls into Bluetooth AVRCP commands.

## 2. High-Level Architecture
The firmware should be organized into five main layers:

1. Application Layer
   - orchestrates system startup, state transitions, and user-visible behavior.

2. Bluetooth Audio Layer
   - handles A2DP connection, streaming, and playback state.

3. Audio Output Layer
   - manages I2S output, DAC configuration, and audio clocking.

4. iPod Emulation Layer
   - handles UART communication, protocol parsing, and handshake behavior.

5. Control Translation Layer
   - converts incoming MMI commands into AVRCP or playback actions.

## 3. Core Components

### 3.1 Main Application
Responsibilities:
- initialize all subsystems on boot,
- maintain system mode state,
- monitor Bluetooth connection state,
- route events between subsystems.

Suggested state machine:
- BOOT
- IDLE
- WAITING_FOR_BLUETOOTH
- CONNECTED
- STREAMING
- ERROR

### 3.2 Bluetooth Manager
Responsibilities:
- initialize Bluetooth stack,
- discover and connect to a phone,
- manage A2DP sink connection,
- expose callbacks for play/pause/next/previous.

Suggested interfaces:
- begin()
- connectToDevice()
- disconnect()
- play()
- pause()
- nextTrack()
- previousTrack()
- setVolume()

### 3.3 Audio Output Manager
Responsibilities:
- configure I2S pins and sample rate,
- receive decoded PCM frames from A2DP,
- push audio to DAC.

Suggested interfaces:
- begin()
- configure(sampleRate, bitsPerSample, channels)
- writeFrame(const uint8_t* data, size_t len)
- setMute(bool)

### 3.4 iPod UART Emulator
Responsibilities:
- communicate over UART with the Audi MMI,
- recognize AAP-style packets,
- respond to handshake and initialization messages,
- interpret button and remote commands.

Suggested interfaces:
- begin()
- processIncomingByte(uint8_t byte)
- handlePacket(const Packet& packet)
- sendResponse(const Packet& response)

### 3.5 Control Translator
Responsibilities:
- map incoming MMI actions to Bluetooth commands,
- support play/pause, next, previous, volume up/down,
- potentially support track metadata requests later.

Suggested interfaces:
- handleCommand(CommandType type)
- handleButtonPress(Button button)
- handleVolumeChange(int delta)

## 4. Data Flow
1. The UART emulation layer receives a control packet from the Audi MMI.
2. The control translator interprets the packet.
3. The translator invokes the Bluetooth manager action.
4. The Bluetooth manager updates playback state.
5. The audio output manager streams Bluetooth audio to the DAC.

## 5. Suggested File Structure
```text
src/
  main.cpp
  app/
    AppManager.h
    AppManager.cpp
  bt/
    BluetoothManager.h
    BluetoothManager.cpp
  audio/
    AudioOutputManager.h
    AudioOutputManager.cpp
  aap/
    AapProtocol.h
    AapProtocol.cpp
  controls/
    ControlTranslator.h
    ControlTranslator.cpp
  config/
    Config.h
```

## 6. Initialization Order
1. Configure GPIO and UART pins.
2. Initialize serial communication.
3. Initialize I2S and DAC.
4. Initialize Bluetooth stack.
5. Start UART packet parser.
6. Enter main loop and process events.

## 7. Event Model
Use a simple event-driven design:
- UART events for incoming MMI commands.
- Bluetooth events for connection and playback state changes.
- Audio events for underrun, mute, or stream health.

## 8. Implementation Strategy
### Phase 1: Bring-up
- verify UART communication,
- verify I2S output,
- verify Bluetooth connection.

### Phase 2: Basic Control
- support play/pause,
- support next/previous,
- support volume changes.

### Phase 3: Protocol Compatibility
- improve AAP-like handshake behavior,
- tune packet handling for the Audi MMI.

### Phase 4: Polish
- add status reporting,
- add logging,
- add recovery logic for disconnects and reconnects.

## 9. Notes and Risks
- The Apple accessory protocol is proprietary and may require reverse-engineering.
- UART packet timing and checksum handling are likely the most critical parts.
- Audio quality depends heavily on correct I2S and DAC configuration.
- The ESP32 Bluetooth stack and A2DP behavior should be tested carefully with real devices.

## 10. Recommended Starting Point
Start with the smallest possible working build:
- Bluetooth connect and stream audio,
- UART parser that recognizes a few commands,
- translator that maps those commands to AVRCP actions.

This will give you a working foundation before adding full protocol compatibility.
