// =======================================================
// Platform: ESP8266 NodeMCU 1.0 (ESP-12E)
// Pinout:
//   - Buzzer:     D1 (GPIO 5) -> GND
//   - Status LED: D4 (GPIO 2) -> GND (via Resistor)
// LoRa (SX1278 / XL1278):
//   - SCK D5 | MISO D6 | MOSI D7 | CS D8 | RST D0 | DIO0 D2
//
// Mirrors the transmitter:
//   - Countdown ticks -> 1 beep per second
//   - Alarm active    -> same siren as transmitter
//   - Disarmed / canceled -> silence
//   - Transmitter off / out of range -> silence after timeout
// =======================================================

#include <SPI.h>
#include <LoRa.h>

#define BUZZER_PIN    5   // D1
#define LED_PIN       2   // D4

#define LORA_CS      15   // D8
#define LORA_RST     16   // D0
#define LORA_DIO0     4   // D2
#define LORA_BAND 433E6

// If no packet arrives for this long while countdown/alarm is running,
// the receiver assumes the transmitter is off and silences itself.
const unsigned long LINK_TIMEOUT = 3000;

enum RxState {
  RX_IDLE,
  RX_COUNTDOWN,
  RX_ALARM
};

RxState state = RX_IDLE;

unsigned long lastPacketTime = 0;
unsigned long lastSirenToggle = 0;
unsigned long ledOffTime = 0;
bool sirenPitchToggle = false;
bool ledTimed = false;

void silence() {
  noTone(BUZZER_PIN);
  digitalWrite(LED_PIN, LOW);
  ledTimed = false;
}

void blinkLed(unsigned long ms) {
  digitalWrite(LED_PIN, HIGH);
  ledOffTime = millis() + ms;
  ledTimed = true;
}

void handlePacket(const String &msg) {
  lastPacketTime = millis();

  if (msg == "STATUS:ARMED") {
    state = RX_IDLE;
    silence();
    Serial.println("STATE: ARMED / IDLE (transmitter started)");

  } else if (msg == "EVENT:COUNTDOWN_START") {
    state = RX_COUNTDOWN;
    silence();
    Serial.println("STATE: COUNTDOWN STARTED");

  } else if (msg.startsWith("TICK:")) {
    state = RX_COUNTDOWN;
    // Silent during the cancel window: no beep, no LED
    Serial.print("STATE: COUNTDOWN (silent) - ");
    Serial.print(msg.substring(5));
    Serial.println(" s left");

  } else if (msg == "EVENT:CANCELED") {
    state = RX_IDLE;
    silence();
    Serial.println("STATE: COUNTDOWN CANCELED");

  } else if (msg == "ALERT:ALARM_ACTIVE") {
    if (state != RX_ALARM) {
      Serial.println("STATE: ALARM ACTIVE !!!");
    }
    state = RX_ALARM;
    ledTimed = false;

  } else if (msg == "EVENT:DISARMED") {
    state = RX_IDLE;
    silence();
    Serial.println("STATE: DISARMED");

  } else {
    Serial.println("STATE: UNKNOWN PACKET");
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println("\nLoRa Receiver starting...");

  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_BAND)) {
    Serial.println("LoRa FAILED - check wiring");
    while (true) {
      delay(1000);
    }
  }

  Serial.println("LoRa OK - waiting for packets...");
}

void loop() {
  // ---- Receive packets ----
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String msg = "";
    while (LoRa.available()) {
      msg += (char)LoRa.read();
    }

    Serial.print("[LoRa RX] \"");
    Serial.print(msg);
    Serial.print("\"  RSSI: ");
    Serial.print(LoRa.packetRssi());
    Serial.println(" dBm");

    handlePacket(msg);

    // Short blink for packets received while idle
    if (state == RX_IDLE) {
      blinkLed(50);
    }
  }

  // ---- Turn off timed LED blink ----
  if (ledTimed && millis() >= ledOffTime) {
    digitalWrite(LED_PIN, LOW);
    ledTimed = false;
  }

  // ---- Siren (same pattern as transmitter) ----
  if (state == RX_ALARM) {
    unsigned long now = millis();
    if (now - lastSirenToggle >= 120) {
      lastSirenToggle = now;
      sirenPitchToggle = !sirenPitchToggle;

      if (sirenPitchToggle) {
        digitalWrite(LED_PIN, HIGH);
        tone(BUZZER_PIN, 3300);
      } else {
        digitalWrite(LED_PIN, LOW);
        tone(BUZZER_PIN, 2700);
      }
    }
  }

  // ---- Link timeout: transmitter off or out of range ----
  if (state != RX_IDLE && millis() - lastPacketTime > LINK_TIMEOUT) {
    Serial.println("[LINK] No signal from transmitter - alarm stopped.");
    state = RX_IDLE;
    silence();
  }
}
