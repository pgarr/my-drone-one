#include <Arduino.h>
#include <Wire.h>

constexpr uint8_t MPU_ADDR = 0x68;
constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;

void writeReg(uint8_t reg, uint8_t val)
{
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

bool readRegs(uint8_t reg, uint8_t *buf, size_t len)
{
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0)
    return false;
  if (Wire.requestFrom((int)MPU_ADDR, (int)len) != (int)len)
    return false;
  for (size_t i = 0; i < len; i++)
    buf[i] = Wire.read();
  return true;
}

void scanI2C()
{
  Serial.println("I2C scan:");
  for (uint8_t addr = 1; addr < 127; addr++)
  {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0)
    {
      Serial.printf("  found 0x%02X\n", addr);
    }
  }
}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  scanI2C();

  uint8_t who = 0;
  if (readRegs(0x75, &who, 1))
  {
    Serial.printf("WHO_AM_I = 0x%02X (MPU-6050 should be 0x68)\n", who);
  }
  else
  {
    Serial.println("WHO_AM_I read failed");
  }

  writeReg(0x6B, 0x00); // PWR_MGMT_1: wake up (chip starts in sleep)
}

void loop()
{
  uint8_t b[14];
  if (!readRegs(0x3B, b, 14))
  {
    Serial.println("read failed");
    delay(500);
    return;
  }
  int16_t ax = (b[0] << 8) | b[1];
  int16_t ay = (b[2] << 8) | b[3];
  int16_t az = (b[4] << 8) | b[5];
  int16_t gx = (b[8] << 8) | b[9];
  int16_t gy = (b[10] << 8) | b[11];
  int16_t gz = (b[12] << 8) | b[13];

  // defaults: accel +-2 g (16384 LSB/g), gyro +-250 dps (131 LSB/dps)
  Serial.printf("a[g] %6.2f %6.2f %6.2f | g[dps] %7.2f %7.2f %7.2f\n",
                ax / 16384.0, ay / 16384.0, az / 16384.0,
                gx / 131.0, gy / 131.0, gz / 131.0);
  delay(200);
}