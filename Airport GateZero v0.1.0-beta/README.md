# Airport GateZero – ESP32 Offline CTF

Airport GateZero is a hardware-based Capture The Flag (CTF) training platform built around an ESP32. It simulates an airport Wi-Fi environment and provides local web-based cybersecurity challenges for learners and pentesting enthusiasts.

![Airport GateZero](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/images/0_image-0.PNG)

## Download – v0.1.0-beta

- **[Download firmware (.ino)](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/Airport_Cyber_GateZero_beta.ino)**
- **[Download LittleFS files (data.zip)](https://github.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/raw/refs/heads/main/Airport%20GateZero%20v0.1.0-beta/data.zip)**
- **[Browse the complete v0.1.0-beta folder](https://github.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/tree/main/Airport%20GateZero%20v0.1.0-beta)**

## Installation

1. Download the firmware file and `data.zip` from the links above.
2. Create an Arduino sketch folder named `Airport_Cyber_GateZero_beta`.
3. Place `Airport_Cyber_GateZero_beta.ino` inside that folder.
4. Extract `data.zip` into the same folder. The extracted `data` directory must sit beside the `.ino` file.
5. Open the `.ino` file in Arduino IDE and select the correct ESP32 board and COM port for your hardware.
6. Install the required Arduino libraries and ESP32 board support used by the firmware.
7. Upload the LittleFS filesystem using the LittleFS uploader installed in your Arduino IDE. In Arduino IDE 2.x, press **Ctrl + Shift + P** and search for the uploader's LittleFS command. The exact command label depends on the uploader version.
8. Upload the firmware to the ESP32.

![Airport GateZero installation](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/images/1_image-1.PNG)

![LittleFS upload](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/images/2_image-2.PNG)

**Important:** The firmware and LittleFS `data` directory must come from the same release. Uploading LittleFS replaces the filesystem contents on the device. Back up any files you need before uploading.

## Firmware Review – v0.1.0-beta

This section summarizes a static review of the published Arduino firmware source. It describes what is visible in the code; it is **not** a claim that the firmware has passed a complete security audit, compilation test, or hardware validation.

### Architecture and implemented components

- **ESP32 access point:** starts a local Wi-Fi access point and uses `192.168.4.1` as its local address.
- **Captive portal:** a DNS server responds to client DNS requests and directs the local web experience to the ESP32.
- **HTTP web server:** serves the portal and supporting files from LittleFS.
- **Local storage:** uses LittleFS for registration records, event logs, and JSON data used by the CTF scenarios.
- **Passenger accounts:** provides registration, login, session cookies, logout, and protected passenger pages.
- **Admin area:** provides an admin login and a session-protected dashboard.
- **UDP heartbeat:** broadcasts a training message to `192.168.4.255:5001` every 60 seconds. The payload includes the simulated `INTENDED_SERVER` address used in a challenge.
- **CTF progression:** validates submitted answers and stores participant progress across 11 sequential missions.
- **Final Wi-Fi challenge:** can switch the device to a second, dedicated training access point.

### CTF learning topics

The mission flow includes Base64/Wi-Fi credential discovery, web resource and source inspection, wordlist investigation, UDP packet analysis, password-hash recovery, passenger/manifest API investigation, log-file enumeration, synthetic payment-traffic analysis, MFA inspection, and a final Wi-Fi handshake exercise.

### Security observations and limitations

- **Demo credentials are present in the source.** They are part of the challenge design and must be treated as public. Never reuse them on real systems or networks.
- **Password hashing:** the registration code uses plain SHA-256 hashes without a per-user salt or a password-specific key-derivation function. This is acceptable only as a deliberately simplified training implementation; it is not suitable for production authentication.
- **HTTP and cookies:** the local web interface uses HTTP, not HTTPS. Cookies are marked HttpOnly and SameSite=Lax, but the local HTTP environment does not provide transport encryption.
- **Intentional CTF exposure:** selected routes, records, challenge clues, and simulated API weaknesses are deliberately exposed for participants to investigate. They should not be copied into a production application.
- **Synthetic data only:** passenger and payment scenarios are training data. Do not enter real personal, account, or payment information.
- **Local network scope:** the firmware starts the ESP32 in access-point mode and uses local services. This source review does not establish the behavior of every client device connected to the access point or prove the absence of all possible external communications.

### Review status

**Review type:** Static source inspection  
**Release:** v0.1.0-beta  
**Compilation on target hardware:** Not independently verified as part of this review  
**Runtime and penetration testing:** Not independently verified as part of this review  
**Security audit:** Not performed

The project is intended for controlled, educational use on equipment and networks you own or are explicitly authorized to test.

## Development transparency

Airport GateZero is an iterative, human- and AI-assisted project. AI-assisted code generation was followed by human configuration, modification, integration, debugging, and testing. The source is published so users can inspect the implementation before running it.

**Learn. Explore. Hack Ethically.**
