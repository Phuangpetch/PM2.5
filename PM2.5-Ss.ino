/*
  DC01 / ACEBOTT PM2.5
  Arduino UNO
  FINAL VERSION (NO CHECKSUM)

  Frame: A5 xx yy zz
         yy = PM2.5 (ug/m3)

  Wiring:
    Pin1 GND -> GND
    Pin2 VCC -> 5V
    Pin4 TXD -> D2
*/

#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =====================
#define PM_RX_PIN   2
#define PM_TX_PIN   3
#define PM_BAUD     9600
#define DEBUG_BAUD  115200
#define HB_MS       1000UL
#define NODATA_MS   2500UL
// =====================

LiquidCrystal_I2C lcd(0x27, 16, 2);
SoftwareSerial pmSerial(PM_RX_PIN, PM_TX_PIN);

uint8_t frame[4] = {0, 0, 0, 0};
uint8_t pos = 0;

uint32_t rxBytes = 0;
uint32_t frames = 0;

float pm25 = 0.0f;

unsigned long lastHB = 0;
unsigned long lastFrameMs = 0;

// ---------------------
// LCD helpers
// ---------------------
static void lcdClearRow(uint8_t row) {
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16; i++) lcd.print(' ');
}

static void lcdPrintCentered(uint8_t row, const String& text) {
  String s = text;
  if (s.length() > 16) s = s.substring(0, 16);
  uint8_t padLeft = (16 - s.length()) / 2;

  lcdClearRow(row);
  lcd.setCursor(padLeft, row);
  lcd.print(s);
}

// float -> "xx.xx"
static String fmt2(float v) {
  char buf[12];
  dtostrf(v, 0, 2, buf);  // width=0, 2 decimals
  return String(buf);
}

void setup() {
  Serial.begin(DEBUG_BAUD);
  pmSerial.begin(PM_BAUD);

  lcd.begin();
  lcd.backlight();

  lcdPrintCentered(0, "AIR QUALITY");
  lcdPrintCentered(1, "Starting...");
  delay(800);

  Serial.println();
  Serial.println(F("==================================="));
  Serial.println(F(" DC01 PM2.5 FINAL (NO CHECKSUM) "));
  Serial.println(F("==================================="));
  Serial.println(F(" Frame: A5 xx yy zz"));
  Serial.println(F(" PM2.5 = yy (ug/m3)"));
  Serial.println(F("-----------------------------------"));
}

void loop() {
  // Read UART
  while (pmSerial.available()) {
    uint8_t b = pmSerial.read();
    rxBytes++;

    // sync on A5
    if (pos == 0 && b != 0xA5) continue;

    frame[pos++] = b;

    if (pos == 4) {
      pos = 0;
      frames++;

      pm25 = (float)frame[2];     // keep as float for xx.xx format
      lastFrameMs = millis();
    }
  }

  // Heartbeat
  if (millis() - lastHB >= HB_MS) {
    lastHB = millis();

    // ----- Serial (full text exactly) -----
    Serial.println();
    Serial.println(F("----------- LIVE -----------"));
    Serial.print(F("RX bytes : ")); Serial.println(rxBytes);
    Serial.print(F("Frames   : ")); Serial.println(frames);

    Serial.print(F("Last RAW : "));
    for (int i = 0; i < 4; i++) {
      if (frame[i] < 0x10) Serial.print('0');
      Serial.print(frame[i], HEX);
      Serial.print(' ');
    }
    Serial.println();

    Serial.print(F("PM2.5 = "));
    Serial.print(pm25, 2);
    Serial.println(F(" ug/m3"));
    Serial.println(F("----------------------------"));

    // ----- LCD (centered, clean) -----
    lcdPrintCentered(0, "AIR QUALITY");

    if (millis() - lastFrameMs > NODATA_MS) {
      lcdPrintCentered(1, "PM2.5=NO DATA");
    } else {
      // Fits 16 chars nicely; full unit is on Serial
      String line2 = "PM2.5=" + fmt2(pm25);
      lcdPrintCentered(1, line2);
    }
  }
}
