/*
 * AS5600_Angle_Reader.ino
 * ------------------------------------------------------------
 * Continuously reads the absolute angle from an AS5600 magnetic
 * encoder module over I2C and prints it to the Serial Monitor.
 *
 * Board  : Arduino Pro Mini (3.3V/8MHz or 5V/16MHz) - also works
 *          on UNO, Nano, Mega without any changes.
 * Wiring : VCC -> VCC (match board voltage)
 *          GND -> GND
 *          SDA -> A4
 *          SCL -> A5
 *          DIR -> GND (clockwise = increasing angle)
 *          OUT -> not connected
 *
 * Serial Monitor baud rate: 115200
 * ------------------------------------------------------------
 */

#include <Wire.h>

const uint8_t AS5600_ADDR      = 0x36;  // fixed I2C address
const uint8_t REG_STATUS       = 0x0B;  // magnet status
const uint8_t REG_RAW_ANGLE_H  = 0x0C;  // raw angle high byte (0x0C-0x0D)

const unsigned long PRINT_INTERVAL_MS = 100;  // print every 100 ms
unsigned long lastPrint = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin();               // A4 = SDA, A5 = SCL on ATmega328P
  Wire.setClock(400000);      // 400 kHz fast mode (AS5600 supports it)

  delay(100);
  Serial.println(F("AS5600 angle reader"));
  Serial.println(F("-------------------"));
  checkMagnet();              // one-time diagnostic at startup
}

void loop() {
  if (millis() - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = millis();

    uint16_t raw = readRawAngle();          // 0 .. 4095
    float degrees = raw * 360.0 / 4096.0;   // 0.088 deg resolution

    Serial.print(F("Raw: "));
    Serial.print(raw);
    Serial.print(F("\tAngle: "));
    Serial.print(degrees, 2);
    Serial.println(F(" deg"));
  }
}

// ---- Read the 12-bit raw angle (registers 0x0C / 0x0D) ----
uint16_t readRawAngle() {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(REG_RAW_ANGLE_H);
  Wire.endTransmission(false);     // repeated start, keep bus
  Wire.requestFrom(AS5600_ADDR, (uint8_t)2);

  if (Wire.available() < 2) return 0;  // bus error -> return 0

  uint16_t highByte = Wire.read();
  uint16_t lowByte  = Wire.read();
  return ((highByte << 8) | lowByte) & 0x0FFF;  // keep 12 bits
}

// ---- Check magnet presence and strength (register 0x0B) ----
void checkMagnet() {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(REG_STATUS);
  Wire.endTransmission(false);
  Wire.requestFrom(AS5600_ADDR, (uint8_t)1);

  if (!Wire.available()) {
    Serial.println(F("ERROR: AS5600 not responding. Check wiring."));
    return;
  }

  uint8_t status = Wire.read();
  bool magnetDetected = status & 0x20;  // MD bit
  bool tooWeak        = status & 0x10;  // ML bit (magnet too far)
  bool tooStrong      = status & 0x08;  // MH bit (magnet too close)

  if (!magnetDetected) {
    Serial.println(F("WARNING: No magnet detected!"));
  } else if (tooWeak) {
    Serial.println(F("Magnet OK but weak - move it closer."));
  } else if (tooStrong) {
    Serial.println(F("Magnet OK but strong - move it away slightly."));
  } else {
    Serial.println(F("Magnet detected, strength OK."));
  }
}
