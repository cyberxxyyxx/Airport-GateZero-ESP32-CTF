# ✈️ Airport GateZero – ESP32 CTF

<p align="center">
  <img src="images/1_timeline.png"
       alt="Airport GateZero ESP32 CTF"
       width="100%">
</p>

### Fully Offline | Open Source | Hardware-Based Cybersecurity Challenges

**Airport GateZero** is a standalone Capture The Flag (CTF) platform built on ESP32 hardware, designed to provide hands-on cybersecurity challenges in an airport-themed Wi-Fi environment.

The platform hosts its own wireless network and web interface, allowing participants to interact with challenges directly through a browser.

No internet connection, cloud infrastructure or external hosting is required during normal operation.

## Download – Airport GateZero v0.1.0-beta

Get the latest beta release of Airport GateZero.

### Download Files

- [**Download Firmware (.ino)**](https://raw.githubusercontent.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/main/Airport%20GateZero%20v0.1.0-beta/Airport_Cyber_GateZero_beta.ino)
- [**Download LittleFS Files (data.zip)**](https://github.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/raw/refs/heads/main/Airport%20GateZero%20v0.1.0-beta/data.zip)

### Installation

1. Download the firmware and `data.zip`.
2. Extract `data.zip` into the Arduino sketch folder.
3. Make sure the `data` directory is located next to the `.ino` file.
4. Open the firmware project in Arduino IDE.
5. Select the appropriate ESP32 board and COM port.
6. Upload the LittleFS filesystem using your installed LittleFS uploader.
7. Upload the firmware to your ESP32.

<mark>**8. The first CTF - the SSID is your password / decode the SSID (base64)**</mark>

<mark>**9. Connect to the Airport GateZero ESP32 Wi-Fi access point.**</mark>

<mark>**10. Open your browser and navigate to http://192.168.4.1/**</mark>

<mark>**11. Enjoy your CTF journey!**</mark>

### Transparency & Open Source

Transparency is an important part of Airport GateZero.

We believe users should be able to inspect the code, understand how the platform works, and review its implementation before running it.

- [**Browse Firmware Source Code**](https://github.com/cyberxxyyxx/Airport-GateZero-ESP32-CTF/tree/main/firmware)

**No blind trust. Inspect the code. Understand what you run.**
---

## Project Overview

Airport GateZero transforms an ESP32 development board into a portable cybersecurity training environment.

Participants connect to the platform's Wi-Fi Access Point, access the local captive portal and explore a series of interactive CTF missions.

The challenges involve investigating web resources, authentication mechanisms, hidden information and application behavior.

The platform is designed for practical learning, experimentation and independent security analysis.

## Main Features

- **Standalone Wi-Fi Access Point** – locally hosted wireless environment.
- **Captive Portal** – airport-themed web entry point.
- **Web Interface** – locally hosted application.
- **Admin Dashboard** – administrative interface.
- **Authentication Challenges** – registration and login exercises.
- **CTF Missions** – interactive cybersecurity challenges.
- **LittleFS Storage** – local filesystem for web resources and application data.
- **Offline Operation** – no internet connection required.
- **Open Source** – firmware and supporting files available for inspection.

## Fully Offline Architecture

Airport GateZero is designed to operate independently of external infrastructure.

The ESP32 provides the wireless network and hosts the application locally.

The platform does not require:

- Cloud services.
- External web hosting.
- External APIs.
- Internet connectivity during normal operation.

This makes Airport GateZero suitable for portable cybersecurity laboratories, isolated environments and hands-on CTF sessions.

## Open-Source Transparency

Security begins with understanding what you run.

Airport GateZero makes its firmware and supporting web resources available for public inspection.

Anyone can download and review the source code before deciding to deploy the platform.

You can inspect:

- Firmware source code.
- HTML, CSS and JavaScript files.
- Authentication and application logic.
- Local filesystem resources.
- Network configuration and communication behavior.
- Third-party libraries and dependencies.

Participants are free to choose their approach: inspect the implementation or attempt to solve the challenges independently.

**No blind trust. Inspect the code before running it.**

## CTF Challenges

The platform features an airport-themed challenge environment with interactive missions.

Depending on the challenge, participants may investigate:

- Web application resources.
- Hidden directories and files.
- Authentication workflows.
- Encoded information.
- Application endpoints.
- Network traffic.

The repository will document individual missions and provide separate walkthroughs where appropriate.

## Technology Stack

| Component | Technology |
|---|---|
| Hardware | ESP32 |
| Firmware | C++ |
| Development | Arduino IDE |
| Wireless | Wi-Fi |
| Web interface | HTML, CSS, JavaScript |
| Filesystem | LittleFS |

## Recommended Testing Tools

Participants can use their preferred tools to investigate the challenges.

- Kali Linux
- Burp Suite
- Gobuster
- Hydra
- Wireshark

These are optional tools used on the participant's computer, not services required by the ESP32.

## Getting Started

1. Clone or download the repository.
2. Review the source code and dependencies.
3. Install Arduino IDE and the ESP32 development environment.
4. Configure the target board.
5. Compile and upload the firmware.
6. Upload the LittleFS filesystem, if required.
7. Power on the ESP32.
8. Connect to the Airport GateZero Wi-Fi network.
9. Open the local captive portal.

Refer to the documentation for detailed installation and configuration instructions.

## Repository Structure

```text
Airport-GateZero-ESP32-CTF/
│
├── README.md
├── LICENSE
├── SECURITY.md
├── CHANGELOG.md
│
├── firmware/
├── data/
├── docs/
├── challenges/
├── screenshots/
└── testing/
```

## Development

Airport GateZero was developed through an iterative human-AI collaboration process.

AI-assisted code generation was used during development, followed by human modifications, integration, debugging and testing.

The repository provides access to the resulting implementation and its supporting resources.

## Responsible Use

Airport GateZero is an educational CTF platform intended for controlled laboratory environments.

Only use the platform and associated testing techniques on hardware and networks you own or have explicit authorization to assess.

Review [SECURITY.md](SECURITY.md) for security reporting information.

## License

Released under the MIT License.

See [LICENSE](LICENSE) for the complete terms.

---

**Airport GateZero – Your Hardware. Your Lab. Your Challenge.**
