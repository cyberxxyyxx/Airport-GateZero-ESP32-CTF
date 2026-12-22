# Airport GateZero – ESP32 Offline CTF

Airport GateZero is a hardware-based Capture The Flag (CTF) training platform built around an ESP32. It simulates an airport Wi-Fi environment and provides local web-based cybersecurity challenges for learners and pentesting enthusiasts.

## Download – v0.1.0-beta

- **[Download firmware (.ino)](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/Airport_Cyber_GateZero_beta.ino)**
- **[Download LittleFS files (data.zip)](https://github.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/raw/refs/heads/main/Airport%20GateZero%20v0.1.0-beta/data.zip)**
- **[Browse the complete v0.1.0-beta folder](https://github.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/tree/main/Airport%20GateZero%20v0.1.0-beta)**

## Download & Installation

### 1. Download

Download the Airport GateZero ZIP or RAR package from GitHub Releases.

![Airport GateZero](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/images/0_image-0.PNG)

### 2. Prepare the Files

- Extract the archive.
- Open the `firmware` folder in Arduino IDE.
- Keep the `data` folder inside the project directory.

![Airport GateZero installation](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/images/1_image-1.PNG)

### 3. Upload LittleFS Files

1. Open Arduino IDE.
2. Press **CTRL + SHIFT + P**.
3. Search for the LittleFS upload command.
4. Select **Upload LittleFS to Pico/ESP8266/ESP32** (depending on your installed uploader).
5. Wait for the upload to finish.

![LittleFS upload](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/images/2_image-2.PNG)

### 4. Upload Firmware

Select your ESP32 board and COM port, then click **Upload** in Arduino IDE.

![LittleFS upload](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/images/3_image-3.PNG)

### Important

Make sure the `firmware` and `data` folders belong to the same project version.

### CTF learning topics

The mission flow includes Base64/Wi-Fi credential discovery, web resource and source inspection, wordlist investigation, UDP packet analysis, password-hash recovery, passenger/manifest API investigation, log-file enumeration, synthetic payment-traffic analysis, MFA inspection, and a final Wi-Fi handshake exercise.


## Development transparency

Airport GateZero is an iterative, human- and AI-assisted project. AI-assisted code generation was followed by human configuration, modification, integration, debugging, and testing. The source is published so users can inspect the implementation before running it.

