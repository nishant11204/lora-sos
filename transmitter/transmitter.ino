// =======================================================
// Platform: ESP8266 NodeMCU 1.0 (ESP-12E)
// Pinout:
//   - Push Button: D3 (GPIO 0)  -> GND
//   - Buzzer:      D1 (GPIO 5)  -> GND
//   - Status LED:  D4 (GPIO 2)  -> GND (via Resistor)
// LoRa SPI Pins (SX1278 / Ra-02):
//   - SCK: D5 (GPIO 14) | MISO: D6 (GPIO 12) | MOSI: D7 (GPIO 13)
//   - CS:  D8 (GPIO 15) | RST: D0 (GPIO 16)  | DIO0: D2 (GPIO 4)
// =======================================================

#include <SPI.h>
#include <LoRa.h>

#define BUTTON_PIN    0   // D3 (GPIO 0)  - don't hold during power-on
#define BUZZER_PIN    5   // D1 (GPIO 5)
#define LED_PIN       2   // D4 (GPIO 2)

#define LORA_CS      15   // D8
#define LORA_RST     16   // D0
#define LORA_DIO0     4   // D2
#define LORA_BAND 433E6

const unsigned long COUNTDOWN_TIME = 5000; // 5 Seconds countdown

enum AlarmState {
  STATE_ARMED_IDLE,
  STATE_COUNTDOWN,
  STATE_ALARM_ACTIVE
};

AlarmState currentState = STATE_ARMED_IDLE;

unsigned long countdownStartTime = 0;
bool lastButtonState = HIGH;
int lastBeepSecond = -1;
unsigned long lastSirenToggle = 0;
bool sirenPitchToggle = false;
bool loraAvailable = false;
unsigned long lastHeartbeat = 0;

void sendLoraPacket(const char* payload) {
  if (!loraAvailable) return;

  Serial.print("[LoRa TX] Sending: ");
  Serial.println(payload);

  LoRa.beginPacket();
  LoRa.print(payload);
  int result = LoRa.endPacket();  // returns 1 on success, 0 on failure

  if (result == 1) {
    Serial.println("[LoRa TX] Signal transmitted successfully!");
  } else {
    Serial.println("[LoRa TX] Transmission FAILED!");
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000); // 2-second delay allowing Serial Monitor to connect

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println("\n==========================================");
  Serial.println("  SYSTEM STARTUP: HARDWARE CHECK          ");
  Serial.println("==========================================");

  // Configure LoRa control pins
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

  // LoRa hardware detection check
  if (LoRa.begin(LORA_BAND)) {
    loraAvailable = true;
    Serial.println("\n******************************************");
    Serial.println("  [LORA STATUS] -> CONNECTED & ACTIVE!    ");
    Serial.println("  Wireless transmission enabled.          ");
    Serial.println("******************************************\n");
    sendLoraPacket("STATUS:ARMED");
  } else {
    loraAvailable = false;

    Serial.println("\n******************************************");
    Serial.println("  [LORA STATUS] -> NOT CONNECTED!        ");
    Serial.println("  Running in Local Standalone Mode.      ");
    Serial.println("******************************************\n");
  }

  Serial.println("Ready! Press button on D3 to trigger or disarm alarm.\n");
}

void loop() {
  bool currentButtonState = digitalRead(BUTTON_PIN);
  bool buttonPressed = (lastButtonState == HIGH && currentButtonState == LOW);

  switch (currentState) {

    // ----------------------------------------------------
    // STATE 1: IDLE / ARMED
    // ----------------------------------------------------
    case STATE_ARMED_IDLE:
      if (buttonPressed) {
        countdownStartTime = millis();
        currentState = STATE_COUNTDOWN;
        lastBeepSecond = -1;
        digitalWrite(LED_PIN, LOW);
        noTone(BUZZER_PIN);

        Serial.println("[EVENT] Button Pressed! 5s Countdown Started...");
        sendLoraPacket("EVENT:COUNTDOWN_START");
      }
      break;

    // ----------------------------------------------------
    // STATE 2: 5-SECOND PRE-ALARM COUNTDOWN
    // ----------------------------------------------------
    case STATE_COUNTDOWN: {
      unsigned long elapsed = millis() - countdownStartTime;

      // Press button during countdown to CANCEL
      if (buttonPressed) {
        currentState = STATE_ARMED_IDLE;
        digitalWrite(LED_PIN, LOW);
        noTone(BUZZER_PIN);

        Serial.println("[EVENT] Countdown CANCELED by operator.");
        sendLoraPacket("EVENT:CANCELED");
        break;
      }

      // 1 Beep per second (at 3.0 kHz high volume pitch)
      int currentSecond = elapsed / 1000;
      if (currentSecond != lastBeepSecond && currentSecond < 5) {
        lastBeepSecond = currentSecond;

        tone(BUZZER_PIN, 3000, 120);
        digitalWrite(LED_PIN, HIGH);
        delay(120);
        digitalWrite(LED_PIN, LOW);

        Serial.print("[COUNTDOWN] Beep ");
        Serial.println(currentSecond + 1);

        char msg[20];
        snprintf(msg, sizeof(msg), "TICK:%d", 5 - currentSecond);
        sendLoraPacket(msg);
      }

      if (elapsed >= COUNTDOWN_TIME) {
        currentState = STATE_ALARM_ACTIVE;
        Serial.println("\n[ALERT] COUNTDOWN EXPIRED! FULL ALARM ACTIVATED!");
        sendLoraPacket("ALERT:ALARM_ACTIVE");
      }
      break;
    }

    // ----------------------------------------------------
    // STATE 3: MAXIMUM VOLUME SIREN (PRESS BUTTON TO DISARM)
    // ----------------------------------------------------
    case STATE_ALARM_ACTIVE:
      // Press button during siren to DISARM
      if (buttonPressed) {
        currentState = STATE_ARMED_IDLE;
        digitalWrite(LED_PIN, LOW);
        noTone(BUZZER_PIN); // Stops siren immediately

        Serial.println("[RESET] Siren Disarmed by operator.\n");
        sendLoraPacket("EVENT:DISARMED");
        break;
      }

      // Repeat the alarm message every second so the receiver knows
      // the transmitter is still on (it stops if the messages stop)
      if (millis() - lastHeartbeat >= 1000) {
        lastHeartbeat = millis();
        sendLoraPacket("ALERT:ALARM_ACTIVE");
      }

      // Max volume pitch alternation (2.7 kHz <-> 3.3 kHz)
      {
        unsigned long currentMillis = millis();
        if (currentMillis - lastSirenToggle >= 120) {
          lastSirenToggle = currentMillis;
          sirenPitchToggle = !sirenPitchToggle;

          if (sirenPitchToggle) {
            digitalWrite(LED_PIN, HIGH);
            tone(BUZZER_PIN, 3300); // Peak loudness high pitch
          } else {
            digitalWrite(LED_PIN, LOW);
            tone(BUZZER_PIN, 2700); // Peak loudness low pitch
          }
        }
      }
      break;
  }

  lastButtonState = currentButtonState;
  delay(20);
}
