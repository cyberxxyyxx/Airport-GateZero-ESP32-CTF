
# Airport GateZero – CTF Walkthrough

**Version:** v0.1.0-beta  
**Platform:** ESP32  
**Missions:** 11  
**Difficulty:** Beginner to Intermediate

Welcome to the Airport GateZero CTF Walkthrough.

This guide documents all 11 missions included in the Airport GateZero ESP32 training platform. Each mission introduces a different cybersecurity concept through practical investigation.

Screenshots and video demonstrations will be added as the walkthrough develops.

---

## Mission 01 – Wi-Fi Password Discovery

**Objective:** Decode the Base64 SSID and identify the Wi-Fi password.

**Skills:** Wi-Fi investigation, Base64 decoding, wireless security fundamentals.

**Solution overview:**
1. Connect to the Airport GateZero environment.
2. Inspect the Wi-Fi network information.
3. Identify the encoded SSID.
4. Decode the Base64 value.
5. Submit the discovered password.

**Screenshots:**  
_Add Mission 01 screenshots here._

**Video demonstration:**  
_Add Mission 01 video here._

**Learning outcome:** Understand how encoded information can reveal sensitive configuration details.

---

## Mission 02 – Image Investigation

**Objective:** Inspect the airport image, discover the hidden clue and identify the file it points to.

**Skills:** Image inspection, metadata and file investigation, web resource discovery.

**Solution overview:**
1. Open the airport image.
2. Inspect the image and its available information.
3. Identify the hidden clue.
4. Locate the referenced file.
5. Submit the filename.

**Screenshots:**  
_Add Mission 02 screenshots here._

**Video demonstration:**  
_Add Mission 02 video here._

**Learning outcome:** Understand how images and web resources can contain clues.

---

## Mission 03 – Hidden Source Investigation

**Objective:** Inspect the web page source and discover hidden information.

**Skills:** HTML inspection, browser Developer Tools, source code investigation.

**Solution overview:**
1. Open the Airport GateZero landing page.
2. Inspect the HTML source.
3. Search for hidden comments or references.
4. Identify the required filename.
5. Submit the answer.

**Screenshots:**  
_Add Mission 03 screenshots here._

**Video demonstration:**  
_Add Mission 03 video here._

**Learning outcome:** Learn why inspecting client-side source code is an important part of web security testing.

---

## Mission 04 – Registration Portal: Wordlist Investigation

**Objective:** Discover the password required to access the registration portal.

**Skills:** Directory enumeration, Gobuster, wordlist investigation.

**Solution overview:**
1. Locate the registration endpoint.
2. Investigate the available wordlist.
3. Use the discovered information to identify the password.
4. Access the registration challenge.
5. Submit the correct answer.

**Screenshots:**  
_Add Mission 04 screenshots here._

**Video demonstration:**  
_Add Mission 04 video here._

**Learning outcome:** Understand how exposed wordlists and weak credentials can create security risks.

---

## Mission 05 – Airport Heartbeat Investigation

**Objective:** Capture the UDP heartbeat and identify the intended server IP address.

**Skills:** Network traffic analysis, UDP, Wireshark, packet inspection.

**Solution overview:**
1. Start Wireshark.
2. Capture traffic from the Airport GateZero network.
3. Apply a UDP port 5001 display filter.
4. Inspect the heartbeat packet.
5. Find the `INTENDED_SERVER` value.
6. Submit the server IP address.

**Screenshots:**  
_Add Mission 05 screenshots here._

**Video demonstration:**  
_Add Mission 05 video here._

**Learning outcome:** Understand how network broadcasts can expose information about infrastructure.

---

## Mission 06 – Admin Authentication: Hash Recovery

**Objective:** Inspect registration records, identify the admin account and recover its password from the SHA-256 hash.

**Skills:** SHA-256, hash identification, password recovery, authentication security.

**Solution overview:**
1. Inspect the registration records.
2. Identify the administrator account.
3. Locate the stored password hash.
4. Analyze the hash using an appropriate offline recovery method.
5. Identify and submit the password.

**Screenshots:**  
_Add Mission 06 screenshots here._

**Video demonstration:**  
_Add Mission 06 video here._

**Learning outcome:** Understand password hashing and the risks of weak password storage practices.

---

## Mission 07 – Passenger Manifest Investigation

**Objective:** Investigate passenger manifests and identify the passenger scheduled to fly to Paris.

**Skills:** API investigation, JSON analysis, web application security, information disclosure.

**Solution overview:**
1. Open the passenger manifest investigation endpoint.
2. Inspect the available passenger records.
3. Search for the flight destination Paris.
4. Identify the passenger.
5. Inspect the investigation note for the next clue.
6. Submit the passenger's name.

**Screenshots:**  
_Add Mission 07 screenshots here._

**Video demonstration:**  
_Add Mission 07 video here._

**Learning outcome:** Understand how exposed API data can reveal sensitive information.

---

## Mission 08 – Log File Discovery

**Objective:** Discover the hidden `.log` file using directory and file enumeration.

**Skills:** Gobuster, directory enumeration, file discovery, log investigation.

**Solution overview:**
1. Identify the logs directory.
2. Use Gobuster to enumerate files ending in `.log`.
3. Identify the discovered log filename.
4. Inspect the file for the next challenge information.
5. Submit the filename.

**Screenshots:**  
_Add Mission 08 screenshots here._

**Video demonstration:**  
_Add Mission 08 video here._

**Learning outcome:** Understand how exposed log files can reveal useful information about an application.

---

## Mission 09 – Wireshark Card Number Investigation

**Objective:** Inspect the authorized training capture and identify the synthetic card number transmitted in the traffic.

**Skills:** Wireshark, PCAP analysis, HTTP traffic inspection, data exposure investigation.

**Solution overview:**
1. Open the provided training capture.
2. Inspect the relevant network traffic.
3. Identify the synthetic card identifier.
4. Submit the discovered number.

**Screenshots:**  
_Add Mission 09 screenshots here._

**Video demonstration:**  
_Add Mission 09 video here._

**Learning outcome:** Understand the risks of transmitting sensitive information without transport encryption.

---

## Mission 10 – MFA Password Discovery

**Objective:** Inspect the final mission page and discover the masked MFA password.

**Skills:** Browser Developer Tools, HTML inspection, JavaScript investigation, MFA security awareness.

**Solution overview:**
1. Open `/final-mission`.
2. Inspect the masked password field.
3. Open browser Developer Tools using F12.
4. Investigate the relevant page elements.
5. Reveal and submit the MFA password.

**Screenshots:**  
_Add Mission 10 screenshots here._

**Video demonstration:**  
_Add Mission 10 video here._

**Learning outcome:** Understand why client-side masking does not protect information that is already delivered to the browser.

---

## Mission 11 – Final Wi-Fi Handshake

**Objective:** Connect to the final Airport GateZero Wi-Fi network and recover its WPA2 password.

**Skills:** Wireless security, WPA2, Wi-Fi handshake analysis, network authentication.

**Solution overview:**
1. Complete the previous mission.
2. Open `/final-mission-CTF`.
3. Activate the final training access point.
4. Connect to the new Airport GateZero SSID.
5. Capture the authorized WPA2 handshake.
6. Analyze the capture in the controlled lab environment.
7. Recover and submit the Wi-Fi password.

**Screenshots:**  
_Add Mission 11 screenshots here._

**Video demonstration:**  
_Add Mission 11 video here._

**Learning outcome:** Understand WPA2 authentication and the role of the four-way handshake.

---

## Project Completion

Congratulations! You have completed all 11 Airport GateZero CTF missions.

Throughout this challenge, you explored:

- Wireless security
- Base64 encoding
- Web enumeration
- HTML source inspection
- Wordlist investigation
- UDP traffic analysis
- Password hash recovery
- API security
- Log file discovery
- Network packet analysis
- MFA and WPA2 security

**Airport GateZero – Learn. Explore. Hack Ethically.**

---

## Disclaimer

Airport GateZero is an educational cybersecurity project designed for controlled lab environments.

All passenger records, credentials and payment-related information are synthetic training data. Perform testing only on equipment and networks you own or are explicitly authorized to assess.
