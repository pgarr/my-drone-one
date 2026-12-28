#include <Arduino.h>
#include <Wire.h>

#include "comm.h"

constexpr uint8_t MPU_ADDR = 0x68;
constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;

constexpr uint32_t LOOP_US = 2000; // 500 Hz
constexpr float ACC_LSB = 8192.0f; // +-4 g
constexpr float GYR_LSB = 65.5f;   // +-500 dps
constexpr float ALPHA = 0.98f;     // complementary filter: gyro weight
constexpr int CAL_SAMPLES = 1000;
constexpr uint32_t FAILSAFE_MS = 300;

float gyroBias[3] = {0, 0, 0};
float roll = 0, pitch = 0; // owned by the flight task after it starts

// snapshot shared with other tasks, guarded by stateMux
struct FlightState
{
  float roll, pitch;
  uint32_t maxGap, late, i2cErrors;
  bool failsafe;
};
FlightState shared = {};
portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;

struct Imu
{
  float ax, ay, az, gx, gy, gz;
};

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

bool readImu(Imu &r)
{
  uint8_t b[14];
  if (!readRegs(0x3B, b, 14))
    return false;
  auto s16 = [&](int i)
  { return (int16_t)((b[i] << 8) | b[i + 1]); };
  r.ax = s16(0) / ACC_LSB;
  r.ay = s16(2) / ACC_LSB;
  r.az = s16(4) / ACC_LSB;
  r.gx = s16(8) / GYR_LSB;
  r.gy = s16(10) / GYR_LSB;
  r.gz = s16(12) / GYR_LSB;
  return true;
}

void flightTask(void *)
{
  TickType_t lastWake = xTaskGetTickCount();
  uint32_t lastTick = micros();
  uint32_t lateCount = 0, i2cErrors = 0;

  for (;;)
  {
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(2)); // 500 Hz (tick = 1 ms)
    uint32_t now = micros();
    uint32_t gap = now - lastTick;
    lastTick = now;
    float dt = gap * 1e-6f;
    if (gap > LOOP_US + 500)
      lateCount++;

    Imu r;
    if (readImu(r))
    {
      float gx = r.gx - gyroBias[0];
      float gy = r.gy - gyroBias[1];
      float accRoll = atan2f(r.ay, r.az) * RAD_TO_DEG;
      float accPitch = atan2f(-r.ax, sqrtf(r.ay * r.ay + r.az * r.az)) * RAD_TO_DEG;

      roll = ALPHA * (roll + gx * dt) + (1.0f - ALPHA) * accRoll;
      pitch = ALPHA * (pitch + gy * dt) + (1.0f - ALPHA) * accPitch;
    }
    else
    {
      i2cErrors++;
    }

    ControlState c = commGetControl();
    // millis() must be read after the snapshot, otherwise the age can underflow
    bool failsafe = !c.valid || millis() - c.lastRxMs > FAILSAFE_MS;

    portENTER_CRITICAL(&stateMux);
    shared.failsafe = failsafe;
    shared.roll = roll;
    shared.pitch = pitch;
    if (gap > shared.maxGap)
      shared.maxGap = gap;
    shared.late = lateCount;
    shared.i2cErrors = i2cErrors;
    portEXIT_CRITICAL(&stateMux);
  }
}

void setup()
{
  Serial.begin(921600);
  Serial.printf("Reset reason: %d\n", (int)esp_reset_reason());
  delay(1000);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  writeReg(0x6B, 0x01); // wake up, clock from gyro PLL
  delay(100);
  writeReg(0x1A, 0x02); // DLPF ~94 Hz
  writeReg(0x19, 0x00); // sample rate divider 0
  writeReg(0x1B, 0x08); // gyro +-500 dps
  writeReg(0x1C, 0x08); // accel +-4 g

  Serial.println("Calibrating gyro, keep the board still...");
  float sum[3] = {0, 0, 0};
  float axs = 0, ays = 0, azs = 0;
  int n = 0;
  for (int i = 0; i < CAL_SAMPLES; i++)
  {
    Imu r;
    if (readImu(r))
    {
      sum[0] += r.gx;
      sum[1] += r.gy;
      sum[2] += r.gz;
      axs += r.ax;
      ays += r.ay;
      azs += r.az;
      n++;
    }
    delay(2);
  }
  if (n == 0)
  {
    Serial.println("IMU read failed");
    while (true)
      delay(1000);
  }
  for (int i = 0; i < 3; i++)
    gyroBias[i] = sum[i] / n;
  axs /= n;
  ays /= n;
  azs /= n;
  roll = atan2f(ays, azs) * RAD_TO_DEG;
  pitch = atan2f(-axs, sqrtf(ays * ays + azs * azs)) * RAD_TO_DEG;
  Serial.printf("Gyro bias: %.2f %.2f %.2f dps\n", gyroBias[0], gyroBias[1], gyroBias[2]);

  commBegin();

  xTaskCreatePinnedToCore(flightTask, "flight", 8192, nullptr,
                          configMAX_PRIORITIES - 2, nullptr, 1);
}
// logging and housekeeping, low priority (outside the flight loop)
void loop()
{
  portENTER_CRITICAL(&stateMux);
  FlightState s = shared;
  shared.maxGap = 0;
  portEXIT_CRITICAL(&stateMux);

  ControlState c = commGetControl();
  Serial.printf("roll %6.1f pitch %6.1f | gap %lu late %lu i2c %lu | "
                "FS %d seq %lu thr %d rpy %d %d %d arm %d ok %lu bad %lu rxgap %lu\n",
                s.roll, s.pitch, (unsigned long)s.maxGap, (unsigned long)s.late,
                (unsigned long)s.i2cErrors, s.failsafe, (unsigned long)c.seq,
                c.throttle, c.roll, c.pitch, c.yaw, c.arm,
                (unsigned long)c.rxOk, (unsigned long)c.rxBad,
                (unsigned long)commTakeMaxRxGap());
  commUpdate();
  delay(100);
}