#ifndef MPU6050_UTILS_H
#define MPU6050_UTILS_H

#include <Arduino.h>
#include "I2C_Utils.h"

// ------------------ MPU6050 Constants ------------------
#define MPU6050_ADDR 0x68
#define PI 3.14159265358979323846f

// Register addresses
#define MPU6050_WHO_AM_I 0x75
#define MPU6050_PWR_MGMT_1 0x6B
#define MPU6050_SIGNAL_PATH_RESET 0x68
#define MPU6050_USER_CTRL 0x6A
#define MPU6050_INT_PIN_CFG 0x37
#define MPU6050_SMPLRT_DIV 0x19
#define MPU6050_CONFIG 0x1A
#define MPU6050_GYRO_CONFIG 0x1B
#define MPU6050_ACCEL_CONFIG 0x1C

// Data registers
#define MPU6050_ACCEL_XOUT_H 0x3B
#define MPU6050_TEMP_OUT_H 0x41
#define MPU6050_GYRO_XOUT_H 0x43

// Self-test registers
#define MPU6050_SELF_TEST_X 0x0D
#define MPU6050_SELF_TEST_Y 0x0E
#define MPU6050_SELF_TEST_Z 0x0F
#define MPU6050_SELF_TEST_A 0x10

// ------------------ MPU6050 Configuration Structure ------------------
struct MPU6050_Config {
  uint8_t accel_range;  // ±2g, ±4g, ±8g, ±16g
  uint16_t gyro_range;  // ±250, ±500, ±1000, ±2000 °/s
};

// ------------------ MPU6050 Data Structures ------------------
struct AccelData {
  float x, y, z;  // Acceleration in g
};

struct GyroData {
  float x, y, z;  // Angular velocity in °/s
};

struct OrientationData {
  float yaw, pitch, roll;  // Angles in degrees
};

// ------------------ Temperature Functions ------------------

/**
 * Read raw temperature value from MPU6050
 * @param temp Pointer to store raw temperature value
 */
void mpu6050_get_temp_raw(int16_t* temp) {
  byte msb, lsb;
  msb = readReg(MPU6050_ADDR, MPU6050_TEMP_OUT_H);
  lsb = readReg(MPU6050_ADDR, MPU6050_TEMP_OUT_H + 1);
  *temp = ((int16_t)msb << 8) | lsb;
}

/**
 * Read temperature in Celsius from MPU6050
 * @param temp_celsius Pointer to store temperature in °C
 */
void mpu6050_get_temp_celsius(float* temp_celsius) {
  int16_t temp;
  mpu6050_get_temp_raw(&temp);
  *temp_celsius = ((float)temp) / 340.0 + 36.53;
}

// ------------------ Gyroscope Functions ------------------

/**
 * Get scale factor for gyroscope based on range
 * @param range Gyroscope range (250, 500, 1000, 2000)
 * @return Scale factor in LSB/(°/s)
 */
float mpu6050_get_gyro_scale(uint16_t range) {
  switch (range) {
    case 0: return 1.0;         // No scaling
    case 250: return 131.0;     // ±250 °/s
    case 500: return 65.5;      // ±500 °/s
    case 1000: return 32.8;     // ±1000 °/s
    case 2000: return 16.4;     // ±2000 °/s
    default: return 131.0;      // Default to ±250 °/s
  }
}

/**
 * Read raw gyroscope data from MPU6050
 * @param range Gyroscope range setting
 * @param gyroRaw Array to store gyroscope data [x, y, z]
 */
void mpu6050_read_gyro_raw(uint16_t range, float* gyroRaw) {
  byte msb, lsb;
  float scale = mpu6050_get_gyro_scale(range);

  // Read X axis
  msb = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H);
  lsb = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 1);
  gyroRaw[0] = (float)(((int16_t)msb << 8) | lsb) / scale;

  // Read Y axis
  msb = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 2);
  lsb = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 3);
  gyroRaw[1] = (float)(((int16_t)msb << 8) | lsb) / scale;

  // Read Z axis
  msb = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 4);
  lsb = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 5);
  gyroRaw[2] = (float)(((int16_t)msb << 8) | lsb) / scale;
}

/**
 * Read gyroscope data and integrate to get orientation
 * @param range Gyroscope range setting
 * @param dt_sec Time delta in seconds since last reading
 * @param yaw Pointer to store yaw angle (0-360°)
 * @param pitch Pointer to store pitch angle (-180 to 180°)
 * @param roll Pointer to store roll angle (-180 to 180°)
 */
void mpu6050_read_gyro_data(uint16_t range, float dt_sec, float* yaw, float* pitch, float* roll) {
  float gyroRaw[3];
  static float integrated_yaw = 0.0f;
  static float integrated_pitch = 0.0f;
  static float integrated_roll = 0.0f;

  mpu6050_read_gyro_raw(range, gyroRaw);

  integrated_yaw += gyroRaw[0] * dt_sec;
  integrated_pitch += gyroRaw[1] * dt_sec;
  integrated_roll += gyroRaw[2] * dt_sec;

  // Normalize yaw to 0-360°
  if (integrated_yaw < 0.0f) integrated_yaw += 360.0f;
  if (integrated_yaw >= 360.0f) integrated_yaw -= 360.0f;

  // Keep pitch and roll within reasonable bounds (-180 to 180°)
  if (integrated_pitch > 180.0f) integrated_pitch -= 360.0f;
  if (integrated_pitch < -180.0f) integrated_pitch += 360.0f;

  if (integrated_roll > 180.0f) integrated_roll -= 360.0f;
  if (integrated_roll < -180.0f) integrated_roll += 360.0f;

  *yaw = integrated_yaw;
  *pitch = integrated_pitch;
  *roll = integrated_roll;
}

// ------------------ Accelerometer Functions ------------------

/**
 * Get scale factor for accelerometer based on range
 * @param range Accelerometer range (2, 4, 8, 16)
 * @return Scale factor in LSB/g
 */
float mpu6050_get_accel_scale(uint8_t range) {
  switch (range) {
    case 0: return 1.0f;        // No scaling
    case 2: return 16384.0f;    // ±2g
    case 4: return 8192.0f;     // ±4g
    case 8: return 4096.0f;     // ±8g
    case 16: return 2048.0f;    // ±16g
    default: return 16384.0f;   // Default to ±2g
  }
}

/**
 * Read raw accelerometer data from MPU6050
 * @param range Accelerometer range setting
 * @param accelRaw Array to store accelerometer data [x, y, z] in g
 */
void mpu6050_read_accel_raw(uint8_t range, float* accelRaw) {
  byte msb, lsb;
  float scale = mpu6050_get_accel_scale(range);

  // Read X axis
  msb = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H);
  lsb = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 1);
  accelRaw[0] = (float)(((int16_t)msb << 8) | lsb) / scale;

  // Read Y axis
  msb = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 2);
  lsb = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 3);
  accelRaw[1] = (float)(((int16_t)msb << 8) | lsb) / scale;

  // Read Z axis
  msb = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 4);
  lsb = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 5);
  accelRaw[2] = (float)(((int16_t)msb << 8) | lsb) / scale;
}

/**
 * Read accelerometer data and calculate pitch and roll
 * @param range Accelerometer range setting
 * @param pitch Pointer to store pitch angle in degrees
 * @param roll Pointer to store roll angle in degrees
 */
void mpu6050_read_accel_data(uint16_t range, float* pitch, float* roll) {
  float accelRaw[3];
  mpu6050_read_accel_raw(range, accelRaw);
  *pitch = atan2f(-accelRaw[0], sqrtf(accelRaw[1] * accelRaw[1] + accelRaw[2] * accelRaw[2])) * 180.0f / PI;
  *roll = atan2f(accelRaw[1], accelRaw[2]) * 180.0f / PI;
}

// ------------------ Self-Test Functions ------------------

/**
 * Perform gyroscope self-test
 * @return true if self-test passed, false otherwise
 */
bool mpu6050_gyro_self_test() {
  uint8_t regVal;
  uint8_t XG_Test, YG_Test, ZG_Test;
  float FT_XG, FT_YG, FT_ZG;
  int16_t XG_STE, YG_STE, ZG_STE, XG_STD, YG_STD, ZG_STD;
  float change_FT_XG, change_FT_YG, change_FT_ZG;
  bool test_passed = true;

  // Read FT values of the gyroscope from registers 13-15
  regVal = readReg(MPU6050_ADDR, MPU6050_SELF_TEST_X);
  XG_Test = regVal & 0x1F;

  regVal = readReg(MPU6050_ADDR, MPU6050_SELF_TEST_Y);
  YG_Test = regVal & 0x1F;

  regVal = readReg(MPU6050_ADDR, MPU6050_SELF_TEST_Z);
  ZG_Test = regVal & 0x1F;

  // Calculate Factory Trim values for gyroscope
  FT_XG = (XG_Test != 0) ? 25 * 131 * pow(1.046, (float)XG_Test - 1) : 0;
  FT_YG = (YG_Test != 0) ? -25 * 131 * pow(1.046, (float)YG_Test - 1) : 0;
  FT_ZG = (ZG_Test != 0) ? 25 * 131 * pow(1.046, (float)ZG_Test - 1) : 0;

  // Enable gyroscope self-test
  writeReg(MPU6050_ADDR, MPU6050_GYRO_CONFIG, 0xE0); // range ±250 dps and enable self-test
  delay(500);

  // Read self-test data
  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H);
  XG_STE = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 1);
  XG_STE = XG_STE | (int16_t)regVal;

  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 2);
  YG_STE = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 3);
  YG_STE = YG_STE | (int16_t)regVal;

  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 4);
  ZG_STE = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 5);
  ZG_STE = ZG_STE | (int16_t)regVal;

  // Disable self-test
  writeReg(MPU6050_ADDR, MPU6050_GYRO_CONFIG, 0x00);
  delay(500);

  // Read normal data
  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H);
  XG_STD = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 1);
  XG_STD = XG_STD | (int16_t)regVal;

  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 2);
  YG_STD = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 3);
  YG_STD = YG_STD | (int16_t)regVal;

  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 4);
  ZG_STD = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_GYRO_XOUT_H + 5);
  ZG_STD = ZG_STD | (int16_t)regVal;

  // Calculate change from factory trim
  change_FT_XG = (FT_XG != 0) ? ((float)XG_STE - (float)XG_STD - FT_XG) / FT_XG : 0;
  change_FT_YG = (FT_YG != 0) ? ((float)YG_STE - (float)YG_STD - FT_YG) / FT_YG : 0;
  change_FT_ZG = (FT_ZG != 0) ? ((float)ZG_STE - (float)ZG_STD - FT_ZG) / FT_ZG : 0;

  // Check test results (±14% tolerance)
  if (!((change_FT_XG > -0.14) && (change_FT_XG < 0.14))) test_passed = false;
  if (!((change_FT_YG > -0.14) && (change_FT_YG < 0.14))) test_passed = false;
  if (!((change_FT_ZG > -0.14) && (change_FT_ZG < 0.14))) test_passed = false;

  return test_passed;
}

/**
 * Perform accelerometer self-test
 * @return true if self-test passed, false otherwise
 */
bool mpu6050_accel_self_test() {
  uint8_t regVal;
  uint8_t XA_Test, YA_Test, ZA_Test;
  float FT_XA, FT_YA, FT_ZA;
  int16_t XA_STE, YA_STE, ZA_STE, XA_STD, YA_STD, ZA_STD;
  float change_FT_XA, change_FT_YA, change_FT_ZA;
  bool test_passed = true;

  // Read FT values of the accelerometer from registers 13-16
  regVal = readReg(MPU6050_ADDR, MPU6050_SELF_TEST_X);
  XA_Test = (regVal >> 5) & 0x07;

  regVal = readReg(MPU6050_ADDR, MPU6050_SELF_TEST_Y);
  YA_Test = (regVal >> 5) & 0x07;

  regVal = readReg(MPU6050_ADDR, MPU6050_SELF_TEST_Z);
  ZA_Test = (regVal >> 5) & 0x07;

  regVal = readReg(MPU6050_ADDR, MPU6050_SELF_TEST_A);
  XA_Test = (XA_Test << 2) | ((regVal >> 4) & 0x03);
  YA_Test = (YA_Test << 2) | ((regVal >> 2) & 0x03);
  ZA_Test = (ZA_Test << 2) | (regVal & 0x03);

  // Calculate Factory Trim values for accelerometer
  FT_XA = (XA_Test != 0) ? 4096 * 0.34 * pow(0.92 / 0.34, ((float)XA_Test - 1) / (pow(2, 5) - 2)) : 0;
  FT_YA = (YA_Test != 0) ? 4096 * 0.34 * pow(0.92 / 0.34, ((float)YA_Test - 1) / (pow(2, 5) - 2)) : 0;
  FT_ZA = (ZA_Test != 0) ? 4096 * 0.34 * pow(0.92 / 0.34, ((float)ZA_Test - 1) / (pow(2, 5) - 2)) : 0;

  // Enable accelerometer self-test
  writeReg(MPU6050_ADDR, MPU6050_ACCEL_CONFIG, 0xF0); // Accel range to ±8g and enable self-test
  delay(500);

  // Read self-test data
  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H);
  XA_STE = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 1);
  XA_STE = XA_STE | (int16_t)regVal;

  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 2);
  YA_STE = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 3);
  YA_STE = YA_STE | (int16_t)regVal;

  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 4);
  ZA_STE = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 5);
  ZA_STE = ZA_STE | (int16_t)regVal;

  // Disable self-test
  writeReg(MPU6050_ADDR, MPU6050_ACCEL_CONFIG, 0x10); // Accel range to ±8g and disable self-test
  delay(500);

  // Read normal data
  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H);
  XA_STD = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 1);
  XA_STD = XA_STD | (int16_t)regVal;

  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 2);
  YA_STD = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 3);
  YA_STD = YA_STD | (int16_t)regVal;

  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 4);
  ZA_STD = (int16_t)regVal << 8;
  regVal = readReg(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H + 5);
  ZA_STD = ZA_STD | (int16_t)regVal;

  // Calculate change from factory trim
  change_FT_XA = (FT_XA != 0) ? ((float)XA_STE - (float)XA_STD - FT_XA) / FT_XA : 0;
  change_FT_YA = (FT_YA != 0) ? ((float)YA_STE - (float)YA_STD - FT_YA) / FT_YA : 0;
  change_FT_ZA = (FT_ZA != 0) ? ((float)ZA_STE - (float)ZA_STD - FT_ZA) / FT_ZA : 0;

  // Check test results (±14% tolerance)
  if (!((change_FT_XA > -0.14) && (change_FT_XA < 0.14))) test_passed = false;
  if (!((change_FT_YA > -0.14) && (change_FT_YA < 0.14))) test_passed = false;
  if (!((change_FT_ZA > -0.14) && (change_FT_ZA < 0.14))) test_passed = false;

  return test_passed;
}

// ------------------ Initialization Functions ------------------

/**
 * Initialize MPU6050 sensor
 * @return true if initialization successful, false otherwise
 */
bool mpu6050_init() {
  uint8_t regVal;

  // Check WHO_AM_I register
  regVal = readReg(MPU6050_ADDR, MPU6050_WHO_AM_I);
  Serial.print("MPU6050 WHO_AM_I register: 0x");
  Serial.print(regVal, HEX);
  if (regVal == 0x68) {
    Serial.println(" - Correct!");
  } else {
    Serial.println(" - Error! Expected 0x68");
    return false;
  }

  // Reset Registers and disable sleep mode
  writeReg(MPU6050_ADDR, MPU6050_PWR_MGMT_1, 0x80); // Reset
  delay(100);
  writeReg(MPU6050_ADDR, MPU6050_PWR_MGMT_1, 0x00); // Disable SLEEP mode

  // Reset Signal Path
  writeReg(MPU6050_ADDR, MPU6050_SIGNAL_PATH_RESET, 0x07);

  // Disable I2C Master Mode
  writeReg(MPU6050_ADDR, MPU6050_USER_CTRL, 0x00);

  // Enable I2C Bypass mode
  writeReg(MPU6050_ADDR, MPU6050_INT_PIN_CFG, 0x02);

  // Perform self-tests
  Serial.print("Performing Gyro self test ");
  bool gyro_test = mpu6050_gyro_self_test();
  Serial.println(gyro_test ? "- Successful!" : "- Failed!");

  Serial.print("Performing Accel self test ");
  bool accel_test = mpu6050_accel_self_test();
  Serial.println(accel_test ? "- Successful!" : "- Failed!");

  // Configure Sample Rate
  writeReg(MPU6050_ADDR, MPU6050_SMPLRT_DIV, 0x00); // No sample rate divider

  // Configure FSYNC & DLPF
  writeReg(MPU6050_ADDR, MPU6050_CONFIG, 0x03); // FSYNC off and Fs = 1kHz Bw = 40 Hz

  return (gyro_test && accel_test);
}

#endif // MPU6050_UTILS_H
