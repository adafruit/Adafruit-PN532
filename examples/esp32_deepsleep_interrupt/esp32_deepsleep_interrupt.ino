/**************************************************************************/
/*!
    @file     esp32_deepsleep_interrupt.ino
    @author   Tim Schröder

    Demonstrates ESP32 deep sleep with wakeup on PN532 IRQ.
*/
/**************************************************************************/

#include <Arduino.h>
#include <Adafruit_PN532.h>

// Pin definitions for PN532 SPI
#define PN532_SCK   4
#define PN532_MISO  5
#define PN532_MOSI  6
#define PN532_SS    7
#define PN532_IRQ   8  // IRQ pin for wakeup

Adafruit_PN532 nfc(PN532_SCK, PN532_MISO, PN532_MOSI, PN532_SS);

void printUID(const uint8_t *uid, uint8_t len) {
  Serial.print("UID: ");
  for (uint8_t i = 0; i < len; ++i) {
    if (uid[i] < 0x10) Serial.print("0");
    Serial.print(uid[i], HEX);
    Serial.print(i < len - 1 ? " " : "");
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(100);

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  if (cause == ESP_SLEEP_WAKEUP_EXT0) {
    Serial.println("Woke up from external interrupt (PN532 IRQ)");
    // Re-init bus without resetting PN532
    nfc.begin_without_reset();
    uint8_t uid[7] = {0};
    uint8_t len = 0;

    if (nfc.readDetectedPassiveTargetID(uid, &len)) {
      Serial.print("Card detected! ");
      printUID(uid, len);
      // Example: Convert UID to decimal (7B_LE_DEC)
      uint64_t cardNum = 0;
      for (uint8_t i = 0; i < 7 && i < len; ++i) {
        cardNum = (cardNum << 8) | uid[len - 1 - i];
      }
      Serial.print("Card number (7B_LE_DEC): ");
      Serial.println(cardNum);
    } else {
      Serial.println("No card detected after wakeup.");
    }
    delay(1000);
  } else {
    Serial.println("Cold boot or other wakeup");
    // Initialize IRQ pin
    pinMode(PN532_IRQ, INPUT_PULLUP);
    nfc.begin();
    uint32_t version = nfc.getFirmwareVersion();
    if (!version) {
      Serial.println("PN532 not found");
      while (true) delay(1000);
    }
    // Configure for interrupt mode
    nfc.SAMConfig();
    Serial.println("PN532 initialized with interrupt support");
    delay(1000);
  }

  // Configure external wakeup on PN532 IRQ (active LOW)
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PN532_IRQ, 0);

  // Start passive target detection for ISO14443A cards (106 kbps)
  nfc.startPassiveTargetIDDetection(PN532_MIFARE_ISO14443A);

  Serial.println("Going to deep sleep. Present card to PN532 to wake up.");
  delay(500);
  esp_deep_sleep_start();
}

void loop() {
  // Not used. Device will sleep in setup().
}
