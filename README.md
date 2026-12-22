# ESP32 Bluetooth Macropad

A custom-built 4×4 Bluetooth macropad powered by an ESP32, designed to make everyday desktop workflows faster through customizable keyboard shortcuts, application launching, and media controls.

The macropad communicates with a companion Python application over Bluetooth Low Energy (BLE). Rather than hardcoding actions into the firmware, key mappings are stored in a JSON configuration file, allowing shortcuts and actions to be changed without reprogramming the ESP32.

## Features

- **4×4 Programmable Key Matrix** – 16 customizable keys for launching applications, opening websites, and triggering shortcuts.
- **Bluetooth Low Energy** – Wireless communication between the ESP32 and a Windows desktop application.
- **Customizable Key Mappings** – Configure each key's action through a JSON file.
- **Application Launcher** – Open desktop applications, shortcuts, and URI-based applications.
- **Website Shortcuts** – Quickly open frequently used websites in a browser.
- **Rotary Encoder** – Adjust system volume by rotating the encoder.
- **Media Controls** – Press the rotary encoder to toggle play/pause.
- **TFT Display** – Integrated display for a visual interface and future functionality.

## Hardware

| Component | Description |
|---|---|
| Microcontroller | ESP32 |
| Key Matrix | 4×4 mechanical keyboard switches |
| Rotary Encoder | EC11-style rotary encoder with push button |
| Display | 1.8" ST7735 TFT display |
| Key Diodes | 1N4148 switching diodes |
| Connectivity | Bluetooth Low Energy |

## Software & Technologies

**Embedded Firmware**
- Arduino C++
- ESP32 Arduino Core
- BLE
- ESP32Encoder
- Adafruit GFX
- Adafruit ST7735

**Desktop Application**
- Python
- Bleak
- JSON
- PyAutoGUI

## Project Structure

```text
macropad/
├── firmware/
│   └── macropad.ino
│
├── desktop/
│   ├── main.py
│   └── key_mappings.json
│
└── README.md
```

*Update the directory names above to match the final repository structure.*

## How It Works

The project uses two main components:

### 1. ESP32 Firmware

The ESP32 handles the physical hardware and input detection.

- Scans the 4×4 key matrix to detect key presses.
- Reads rotary encoder movement and button presses.
- Converts hardware inputs into predefined identifiers.
- Sends the identifiers to the desktop application through BLE notifications.

### 2. Python Desktop Application

The Python application listens for incoming BLE notifications and determines which action to execute.

When a key is pressed, the ESP32 sends its corresponding identifier. Python looks up that identifier in `key_mappings.json` and executes the configured action.

This separation allows the macropad's functionality to be customized without modifying or uploading new firmware.

## Configuration

Key mappings are stored in `key_mappings.json`.

Example:

```json
{
  "keys": {
    "1": {
      "type": "website",
      "path": "https://github.com/"
    },
    "2": {
      "type": "application",
      "path": "C:\\Path\\To\\Visual Studio Code.lnk"
    },
    "3": {
      "type": "uri",
      "path": "spotify:"
    }
  }
}
```

### Supported Action Types

| Type | Description | Example |
|---|---|---|
| `website` | Opens a website in the browser | `https://github.com/` |
| `application` | Launches an application or shortcut | `C:\Path\To\App.lnk` |
| `uri` | Opens an application through a URI scheme | `spotify:` |

### Rotary Encoder Actions

| Input | Action |
|---|---|
| Clockwise rotation | Volume up |
| Counterclockwise rotation | Volume down |
| Button press | Play/pause |

## Getting Started

### Requirements

- ESP32 development board
- Arduino IDE
- Python 3
- Windows computer with Bluetooth support

### 1. Upload the Firmware

1. Open the firmware project in Arduino IDE.
2. Install the required Arduino libraries.
3. Select your ESP32 board and COM port.
4. Upload the firmware.
5. Open Serial Monitor at `115200` baud.

### 2. Install Python Dependencies

Install the required packages:

```bash
pip install bleak pyautogui
```

### 3. Configure Key Mappings

Edit `key_mappings.json` to assign applications, websites, and other actions to individual keys.

### 4. Run the Desktop Application

Start the Python application:

```bash
python main.py
```

The application scans for the ESP32 Bluetooth device, connects to it, and listens for key press notifications.

Once connected, pressing a macropad key triggers its configured action.