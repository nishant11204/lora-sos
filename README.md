# lora-sos
long range  wireless SOS system built with lora and microcontrollers 
## Demo
* **Video Demo:** [Watch Prototype Demo](https://youtu.be/35-7FbYyz0w?si=WMmGraojzeCj93Us)

## Overview
In remote areas, campuses, or disaster zones where cellular connectivity is unreliable or unavailable, standard emergency alerts fail. **Rakshak** solves this using low-power, long-range LoRa (Long Range) radio communication between a portable SOS transmitter node and a base receiver station.

## How It Works
1. **Trigger:** Pressing the physical SOS trigger on the portable unit initiates an emergency distress broadcast.
2. **LoRa Transmission:** The transmitter encodes an alert payload and broadcasts it over sub-GHz LoRa radio waves for high obstacle penetration and low power draw.
3. **Reception & Alerting:** The receiver unit captures the incoming packet, reads signal quality metrics (RSSI/SNR), and triggers an immediate visual/audio/serial alert.

## Hardware & Tech Stack
* **Microcontroller:** [e.g., ESP32 / Node Mcu esp8266]
* **LoRa Transceiver:** [e.g., Ra-02/SX1278 (433 MHz) ]
* **Language:** Embedded C++ (Arduino Framework)
* **Key Libraries:** `LoRa.h`, `SPI.h`

## Repository Structure
* `/transmitter` — Firmware for the portable SOS beacon node
* `/receiver` — Firmware for the base receiver unit
* `/media` — Prototype photos and wiring diagrams

## Key Testing Takeaways
* Validated reliable packet delivery across [e.g., 300m+] in non-line-of-sight outdoor conditions.
* Verified low-latency alert triggering and monitored RSSI/SNR values to evaluate link stability.

## Future Improvements
* Integrate a GPS module (e.g., NEO-6M) to transmit live coordinates inside the SOS packet.
* Build a Python/web dashboard on the receiver end to log alerts and display locations on a live map.
