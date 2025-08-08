# T-HMI Web Radio

A simple web radio player for the LILYGO T-HMI ESP32-S3 development board.

## Features

- **WiFi Connectivity**: Automatically connects to a known WiFi network. Uses WiFiManager to create a captive portal for initial setup.
- **Web Radio Streaming**: Plays audio from a predefined list of internet radio stations.
- **Touchscreen Interface**: Simple and intuitive touch controls for changing stations and adjusting volume.
- **Metadata Display**: Shows the radio station name and current track information on the TFT display.
- **Persistent Storage**: Remembers the last played radio station and automatically tunes to it on startup.

## Requirements

### Hardware
- **LILYGO T-HMI ESP32-S3**: This project is specifically designed for this board.
- **USB-C Cable**: For power and programming.

### Software
- **Arduino IDE**: Version 2.0 or later.
- **ESP32 Board Support**: You'll need to add the ESP32 boards manager URL to your Arduino IDE preferences.
- **Libraries**:
  - `WiFiManager`
  - `ESP8266Audio` (works with ESP32 as well)
  - `TFT_eSPI`
  - `XPT2046_Touchscreen`

## Setup

1. **Install Arduino IDE**: Download and install the latest version of the [Arduino IDE](https://www.arduino.cc/en/software).
2. **Configure ESP32 Support**:
   - In the Arduino IDE, go to `File` > `Preferences`.
   - Add `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json` to the "Additional Boards Manager URLs" field.
   - Go to `Tools` > `Board` > `Boards Manager`, search for "esp32", and install the package by Espressif Systems.
3. **Install Libraries**:
   - Go to `Sketch` > `Include Library` > `Manage Libraries...`.
   - Search for and install the following libraries:
     - `WiFiManager` by tzapu
     - `ESP8266Audio` by Earle F. Philhower, III
     - `TFT_eSPI` by Bodmer
     - `XPT2046_Touchscreen` by Paul Stoffregen
4. **Configure `TFT_eSPI`**:
   - You will need to configure the `TFT_eSPI` library for the T-HMI board. This typically involves editing the `User_Setup.h` file within the library's folder. Refer to the LILYGO T-HMI documentation for the correct settings.
5. **Upload the Sketch**:
   - Open the `T-HMI_Web_Radio.ino` file in the Arduino IDE.
   - Select the correct board (`ESP32S3 Dev Module` or a specific T-HMI profile if available) and COM port from the `Tools` menu.
   - Click the "Upload" button.

## Usage

1. **First-Time WiFi Setup**:
   - On the first boot, the device will create a WiFi access point named "My_Radio".
   - Connect to this network with your phone or computer.
   - A captive portal should open in your web browser. If not, navigate to `192.168.4.1`.
   - Select your home WiFi network, enter the password, and save. The device will restart and connect to your network.
2. **Controlling the Radio**:
   - **Next/Prev**: Tap the "Next" or "Prev" buttons on the screen to cycle through the radio stations.
   - **Volume**: Tap "Vol +" or "Vol -" to adjust the volume. The current volume level is displayed on the screen.
