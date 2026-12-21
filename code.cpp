#include <Arduino.h>
#include <Wire.h>

static const int SDA_PIN = 8;
static const int SCL_PIN = 9;
static const uint8_t BQ_ADDR = 0x6B;

static const uint8_t REG_CHG_0 = 0x0F;
static const uint8_t REG_ST_0  = 0x1B;
static const uint8_t REG_ST_1  = 0x1C;
static const uint8_t REG_ADC_C = 0x2E;
static const uint8_t REG_VBUS  = 0x35;
static const uint8_t REG_VBAT  = 0x3B;

bool write8(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(BQ_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool readN(uint8_t reg, uint8_t *buf, size_t len) {
  Wire.beginTransmission(BQ_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(BQ_ADDR, len) != len) return false;
  for (size_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

uint16_t readMv(uint8_t reg) {
  uint8_t b[2] = {0};
  if (!readN(reg, b, 2)) return 0;
  return (static_cast<uint16_t>(b[0]) << 8) | b[1];
}

void setAdc(bool on) {
  uint8_t v = 0;
  if (!readN(REG_ADC_C, &v, 1)) return;
  v = on ? (v | (1 << 7)) : (v & ~(1 << 7));
  write8(REG_ADC_C, v);
}

void setOtg(bool on) {
  uint8_t v = 0;
  if (!readN(REG_CHG_0, &v, 1)) return;
  v = on ? (v | (1 << 6)) : (v & ~(1 << 6));
  write8(REG_CHG_0, v);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN, 400000);
  setAdc(true);
}

void loop() {
  uint16_t vbat = readMv(REG_VBAT);
  uint16_t vbus = readMv(REG_VBUS);
  uint8_t st0 = 0, st1 = 0;
  readN(REG_ST_0, &st0, 1);
  readN(REG_ST_1, &st1, 1);

  Serial.printf("VBAT=%.2fV VBUS=%.2fV ST0=0x%02X ST1=0x%02X\n",
                vbat / 1000.0f, vbus / 1000.0f, st0, st1);
  delay(1000);
}
