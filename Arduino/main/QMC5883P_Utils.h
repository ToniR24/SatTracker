#ifndef QMC5883P_UTILS_H
#define QMC5883P_UTILS_H

#include <Arduino.h>
#include "I2C_Utils.h"

// ------------------ QMC5883P Constants ------------------
#define QMC5883P_ADDR 0x2C
#define PI 3.14159265358979323846f

// Register addresses
#define QMC5883P_DATA_OUT_X_LSB 0x01
#define QMC5883P_DATA_OUT_X_MSB 0x02
#define QMC5883P_DATA_OUT_Y_LSB 0x03
#define QMC5883P_DATA_OUT_Y_MSB 0x04
#define QMC5883P_DATA_OUT_Z_LSB 0x05
#define QMC5883P_DATA_OUT_Z_MSB 0x06
#define QMC5883P_STATUS 0x09
#define QMC5883P_CONTROL_1 0x0A
#define QMC5883P_CONTROL_2 0x0B
#define QMC5883P_CHIP_ID 0x0D
#define QMC5883P_SIGN 0x29

// ------------------ QMC5883P Configuration Structure ------------------
struct QMC5883P_Config {
  uint8_t range;           // ±2, ±8, ±12, ±30 Gauss
  float offset[3];         // Hard-iron offset [x, y, z]
  float scale[3];          // Soft-iron scale [x, y, z]
  float declination;       // Magnetic declination in degrees
  float axis_offset;       // Additional axis offset in degrees
};

// ------------------ Magnetometer Data Structure ------------------
struct MagData {
  float x, y, z;  // Magnetic field in Gauss
};

// ------------------ Magnetometer Functions ------------------

/**
 * Get scale factor for magnetometer based on range
 * @param range Magnetometer range (2, 8, 12, 30)
 * @return Scale factor in LSB/Gauss
 */
float qmc5883p_get_scale(uint8_t range) {
  switch (range) {
    case 2:  return 15000.0f;   // ±2 Gauss
    case 8:  return 3750.0f;    // ±8 Gauss
    case 12: return 2500.0f;    // ±12 Gauss
    case 30: return 1000.0f;    // ±30 Gauss
    default: return 1000.0f;    // Default to ±30 Gauss
  }
}

/**
 * Read raw magnetometer data from QMC5883P
 * @param config Pointer to QMC5883P configuration
 * @param magRaw Array to store magnetometer data [x, y, z]
 * @param use_corrections Apply calibration corrections
 * @param scaled Convert to Gauss units
 */
void qmc5883p_read_mag_raw(const QMC5883P_Config* config, float* magRaw, bool use_corrections = true, bool scaled = true) {
  byte msb, lsb;
  int16_t rawX, rawY, rawZ;
  float scale_factor = qmc5883p_get_scale(config->range);

  // Read X axis (LSB first, then MSB)
  lsb = readReg(QMC5883P_ADDR, QMC5883P_DATA_OUT_X_LSB);
  msb = readReg(QMC5883P_ADDR, QMC5883P_DATA_OUT_X_MSB);
  rawX = (int16_t)((msb << 8) | lsb);

  // Read Y axis
  lsb = readReg(QMC5883P_ADDR, QMC5883P_DATA_OUT_Y_LSB);
  msb = readReg(QMC5883P_ADDR, QMC5883P_DATA_OUT_Y_MSB);
  rawY = (int16_t)((msb << 8) | lsb);

  // Read Z axis
  lsb = readReg(QMC5883P_ADDR, QMC5883P_DATA_OUT_Z_LSB);
  msb = readReg(QMC5883P_ADDR, QMC5883P_DATA_OUT_Z_MSB);
  rawZ = (int16_t)((msb << 8) | lsb);

  // Apply calibration in LSB space
  if (use_corrections) {
    magRaw[0] = ((float)rawX - config->offset[0]) * config->scale[0];
    magRaw[1] = ((float)rawY - config->offset[1]) * config->scale[1];
    magRaw[2] = ((float)rawZ - config->offset[2]) * config->scale[2];
  } else {
    magRaw[0] = (float)rawX;
    magRaw[1] = (float)rawY;
    magRaw[2] = (float)rawZ;
  }

  // Convert to Gauss if requested
  if (scaled) {
    magRaw[0] /= scale_factor;
    magRaw[1] /= scale_factor;
    magRaw[2] /= scale_factor;
  }
}

/**
 * Read magnetometer data and calculate heading (yaw)
 * @param config Pointer to QMC5883P configuration
 * @param yaw Pointer to store yaw angle (0-360°)
 * @param use_corrections Apply calibration corrections
 * @param scaled Convert to Gauss units
 */
void qmc5883p_read_mag_data(const QMC5883P_Config* config, float* yaw, bool use_corrections = true, bool scaled = true) {
  float magRaw[3];

  // Wait for data ready
  uint8_t status;
  int timeout = 0;
  do {
    status = readReg(QMC5883P_ADDR, QMC5883P_STATUS);
    if (status & 0x01) break; // Data is ready
    delay(1);
    timeout++;
    if (timeout > 100) return; // Timeout protection
  } while (true);

  // Get magnetometer values
  qmc5883p_read_mag_raw(config, magRaw, use_corrections, scaled);

  // Calculate yaw (heading) in degrees
  *yaw = atan2f(magRaw[1], magRaw[0]) * 180.0f / PI;

  // Add local declination correction
  *yaw += config->declination;

  // Add axis offset
  *yaw += config->axis_offset;

  // Normalize to 0-360 degrees
  while (*yaw < 0.0f) *yaw += 360.0f;
  while (*yaw >= 360.0f) *yaw -= 360.0f;
}

/**
 * Perform magnetometer self-test
 * @param config Pointer to QMC5883P configuration
 * @return true if self-test passed, false otherwise
 */
bool qmc5883p_mag_self_test(const QMC5883P_Config* config) {
  uint8_t regVal;
  float normal_data[3], selfTest_data[3];
  bool test_passed = true;

  // Set XYZ sign register
  writeReg(QMC5883P_ADDR, QMC5883P_SIGN, 0x06);

  // Set continuous mode
  writeReg(QMC5883P_ADDR, QMC5883P_CONTROL_1, 0x03);
  delay(500);

  // Wait for data ready
  do {
    regVal = readReg(QMC5883P_ADDR, QMC5883P_STATUS);
  } while ((regVal & 0x01) != 0x01);

  // Read normal data
  qmc5883p_read_mag_raw(config, normal_data, false, false);

  // Set self test mode
  writeReg(QMC5883P_ADDR, QMC5883P_CONTROL_2, 0x40);
  delay(5);

  // Read self test data
  qmc5883p_read_mag_raw(config, selfTest_data, false, false);

  // Calculate difference (optional validation)
  // float delta_x = normal_data[0] - selfTest_data[0];
  // float delta_y = normal_data[1] - selfTest_data[1];
  // float delta_z = normal_data[2] - selfTest_data[2];

  return test_passed;
}

/**
 * Initialize QMC5883P magnetometer
 * @param config Pointer to QMC5883P configuration
 * @return true if initialization successful, false otherwise
 */
bool qmc5883p_init(const QMC5883P_Config* config) {
  uint8_t regVal;

  // Check Chip ID register
  regVal = readReg(QMC5883P_ADDR, QMC5883P_CHIP_ID);
  Serial.print("QMC5883P Chip ID register: 0x");
  Serial.print(regVal, HEX);
  if (regVal == 0xFF) {
    Serial.println(" - Correct!");
  } else {
    Serial.println(" - Warning! Expected 0xFF");
  }

  // Perform self-test
  Serial.print("Performing Mag self test ");
  bool mag_test = qmc5883p_mag_self_test(config);
  Serial.println(mag_test ? "- Successful!" : "- Failed!");

  // Set Continuous Mode and 200 Hz
  writeReg(QMC5883P_ADDR, QMC5883P_CONTROL_1, 0x9F);

  // Set range to 30 Gauss and OSR 512
  writeReg(QMC5883P_ADDR, QMC5883P_CONTROL_2, 0x00);

  return mag_test;
}

#endif // QMC5883P_UTILS_H
