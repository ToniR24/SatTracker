#include <Wire.h>
#include "I2C_Utils.h"
#include "MPU6050_Utils.h"
#include "QMC5883P_Utils.h"
#include "NEMA17_Utils.h"
#include "PanTilt_Utils.h"

// ------------------ System Configuration ------------------

// Pan-Tilt System
PanTiltSystem panTilt;

// Sensor configurations
QMC5883P_Config magConfig = {
  .range = 30,  // ±30 Gauss
  .offset = {138.100000, 10.950000, -440.250000},  // Hard-iron calibration
  .scale = {0.709889, 0.693152, 5.331848},         // Soft-iron calibration
  .declination = 1.97f,                             // Magnetic declination in degrees
  .axis_offset = -85.0f                             // Axis offset in degrees
};

MPU6050_Config imuConfig = {
  .accel_range = 2,    // ±2g
  .gyro_range = 250    // ±250 °/s
};

// Pin definitions
const int AZ_STEP_PIN = 4;
const int AZ_DIR_PIN  = 5;
const int EL_STEP_PIN = 2;
const int EL_DIR_PIN  = 3;

// Motor parameters
const float FULL_STEP = 1.8;        // degrees per full step
const float AZ_GEAR_RATIO = 17.0 / 144.0;  // azimuth gear ratio
const float EL_GEAR_RATIO = 21.0 / 64.0;   // elevation gear ratio

// ------------------ Calibration & Homing Functions ------------------

/**
 * Find pitch zero position using accelerometer
 */
void find_pitch_zero() {
  float pitch, roll;
  bool pitch_zero_found = false;
  int counter = 0;
  float pitch_sum = 0;
  float pitch_avg = 0;

  // Average 20 measurements
  for (int i = 0; i < 20; i++) {
    mpu6050_read_accel_data(imuConfig.accel_range, &pitch, &roll);
    pitch_sum += pitch;
    delay(1);
  }
  pitch_avg = pitch_sum / 20;

  if (sqrt(pow(pitch_avg, 2)) < panTilt.elevation.degPerStep / 2) {
    pitch_zero_found = true;
  }
  delay(100);

  // Iterative correction
  while (!pitch_zero_found && counter < 10) {
    pantilt_move_elevation(&panTilt, -pitch_avg);
    delay(500);

    // Read 20 measurements and average
    pitch_sum = 0;
    for (int i = 0; i < 20; i++) {
      mpu6050_read_accel_data(imuConfig.accel_range, &pitch, &roll);
      pitch_sum += pitch;
    }
    pitch_avg = pitch_sum / 20;

    if (sqrt(pow(pitch_avg, 2)) <= 0.5) {
      pitch_zero_found = true;
    }
    delay(500);
    counter++;
  }
}

/**
 * Find yaw zero position using magnetometer
 */
void find_yaw_zero() {
  float yaw = 0.0;
  float yaw_sum = 0.0;
  float yaw_comp;
  int num_readings = 20;

  // Read magnetometer data
  for (int i = 0; i < num_readings; i++) {
    qmc5883p_read_mag_data(&magConfig, &yaw);
    delay(1);
    yaw_sum += yaw;
  }
  yaw = yaw_sum / num_readings;
  yaw_comp = yaw - 360;

  Serial.print(F("Measured Yaw: "));
  Serial.println(yaw);
  Serial.print(F("Measured complementary Yaw: "));
  Serial.println(yaw_comp);

  delay(2000);
  
  while (yaw > 5.0 && yaw_comp < -5.0) {
    // Take shortest path
    if (sqrt(pow(yaw, 2)) > sqrt(pow(yaw_comp, 2))) {
      yaw = yaw_comp;
    }
    pantilt_move_azimuth(&panTilt, -yaw);
    delay(100);

    // Read magnetometer data again
    yaw_sum = 0;
    for (int i = 0; i < num_readings; i++) {
      qmc5883p_read_mag_data(&magConfig, &yaw);
      delay(1);
      yaw_sum += yaw;
    }
    yaw = yaw_sum / num_readings;
    yaw_comp = yaw - 360;
    
    Serial.print(F("Measured Yaw: "));
    Serial.println(yaw);
    Serial.print(F("Measured complementary Yaw: "));
    Serial.println(yaw_comp);
    delay(2000);
  }

  Serial.print(F("Yaw (zeroed): "));
  Serial.println(yaw);
}

/**
 * Find home position (zero pitch and yaw)
 */
void find_home() {
  find_pitch_zero();
  delay(100);
  find_yaw_zero();
  delay(100);
}

/**
 * Sweep azimuth and collect magnetometer calibration data
 */
void sweep_az() {
  float azSweepStepDeg = 5.0; // degrees
  float magData[3];
  uint8_t regVal;
  int meas = 20;

  // Find zero position (home)
  find_pitch_zero();
  delay(100);

  // Forward azimuth sweep (0 to 450 degrees)
  for (float azAngle = 0; azAngle < 450; azAngle += azSweepStepDeg) {
    // Take magnetometer measurements
    for (int i = 0; i < meas; i++) {
      do {
        regVal = readReg(QMC5883P_ADDR, QMC5883P_STATUS);
      } while ((regVal & 0x01) != 0x01);

      qmc5883p_read_mag_raw(&magConfig, magData, false, false);
      Serial.print(magData[0]);
      Serial.print(",");
      Serial.print(magData[1]);
      Serial.print(",");
      Serial.println(magData[2]);
      delay(1);
    }

    // Move to next azimuth position
    pantilt_move_azimuth(&panTilt, azSweepStepDeg);
    delay(50);
  }

  Serial.println(F("END"));
}

/**
 * Print average accelerometer pitch
 */
void print_accel_pitch() {
  float pitch, roll;
  float pitch_sum = 0;
  float pitch_avg = 0;

  for (int i = 0; i < 20; i++) {
    mpu6050_read_accel_data(8, &pitch, &roll);
    delay(1);
    pitch_sum += pitch;
  }
  pitch_avg = pitch_sum / 20;
  Serial.print(F("Accel Pitch: "));
  Serial.println(pitch_avg);
}

// ------------------ Command Parser ------------------

/**
 * Parse and execute commands from serial
 * @param cmd Command buffer (char array)
 */
void parse_command(char* cmd) {
  if (strcmp(cmd, "GET_CALIBRATION") == 0) {
    sweep_az();
    
  } else if (strncmp(cmd, "SET_CALIBRATION ", 16) == 0) {
    // Parse comma-separated values
    char* ptr = cmd + 16;
    float values[6];
    
    for (int i = 0; i < 6; i++) {
      values[i] = atof(ptr);
      ptr = strchr(ptr, ',');
      if (i < 5 && ptr == NULL) {
        Serial.println(F("ERROR: Expected 6 comma-separated values"));
        return;
      }
      if (ptr) ptr++; // Move past comma
    }
    
    // Validate scale values (should be non-zero)
    if (values[3] != 0.0 && values[4] != 0.0 && values[5] != 0.0) {
      // Update magnetometer configuration
      magConfig.offset[0] = values[0];
      magConfig.offset[1] = values[1];
      magConfig.offset[2] = values[2];
      magConfig.scale[0] = values[3];
      magConfig.scale[1] = values[4];
      magConfig.scale[2] = values[5];
      
      Serial.println(F("OK"));
      Serial.print(F("Offset: "));
      Serial.print(magConfig.offset[0], 6);
      Serial.print(',');
      Serial.print(magConfig.offset[1], 6);
      Serial.print(',');
      Serial.println(magConfig.offset[2], 6);
      Serial.print(F("Scale: "));
      Serial.print(magConfig.scale[0], 6);
      Serial.print(',');
      Serial.print(magConfig.scale[1], 6);
      Serial.print(',');
      Serial.println(magConfig.scale[2], 6);
    } else {
      Serial.println(F("ERROR: Scale values cannot be zero"));
    }
    
  } else if (strcmp(cmd, "HOME") == 0) {
    find_home();
    
  } else if (strcmp(cmd, "GET_ACCEL_PITCH") == 0) {
    print_accel_pitch();
    
  } else if (strcmp(cmd, "START") == 0) {
    // Continuous magnetometer data transmission
    Serial.println(F("Starting continuous magnetometer data transmission..."));

    char stopCmd[10];
    while (true) {
      // Check for stop command
      if (Serial.available()) {
        int len = 0;
        while (Serial.available() && len < 9) {
          char c = Serial.read();
          if (c == '\n' || c == '\r') break;
          stopCmd[len++] = c;
        }
        stopCmd[len] = '\0';
        
        if (strcmp(stopCmd, "STOP") == 0 || strcmp(stopCmd, "END") == 0) {
          Serial.println(F("END"));
          break;
        }
      }

      // Wait for magnetometer data ready
      uint8_t status;
      int timeout = 0;
      do {
        status = readReg(QMC5883P_ADDR, QMC5883P_STATUS);
        if (status & 0x01) break;
        delay(1);
        timeout++;
        if (timeout > 100) break;
      } while (true);

      if (timeout <= 100) {
        float magData[3];
        qmc5883p_read_mag_raw(&magConfig, magData, true, true);

        Serial.print(magData[0], 6);
        Serial.print(',');
        Serial.print(magData[1], 6);
        Serial.print(',');
        Serial.println(magData[2], 6);
      }

      delay(1);
    }
    
  } else if (strcmp(cmd, "GET_HEADING") == 0) {
    float yaw;
    float yaw_sum = 0;
    int valid_readings = 0;

    for (int i = 0; i < 10; i++) {
      // Wait for data ready with timeout
      int timeout_count = 0;
      do {
        uint8_t status = readReg(QMC5883P_ADDR, QMC5883P_STATUS);
        if (status & 0x01) break;
        delay(1);
        timeout_count++;
        if (timeout_count > 100) break;
      } while (true);

      if (timeout_count <= 100) {
        qmc5883p_read_mag_data(&magConfig, &yaw);

        if (!isnan(yaw) && yaw >= 0.0 && yaw <= 360.0) {
          yaw_sum += yaw;
          valid_readings++;
        }
      }
      delay(10);
    }

    if (valid_readings > 0) {
      float avg_heading = yaw_sum / valid_readings;
      Serial.print(F("Heading: "));
      Serial.println(avg_heading, 2);
    } else {
      Serial.println(F("Error: No valid heading readings"));
    }
    
  } else if (strncmp(cmd, "MV_AZ ", 6) == 0) {
    float degrees = atof(cmd + 6);

    Serial.print(F("Moving azimuth "));
    Serial.print(degrees);
    Serial.println(F(" degrees"));

    pantilt_move_azimuth(&panTilt, degrees);
    Serial.println(F("Azimuth move completed"));
    
  } else if (strncmp(cmd, "MV_EL ", 6) == 0) {
    float degrees = atof(cmd + 6);

    Serial.print(F("Moving elevation "));
    Serial.print(degrees);
    Serial.println(F(" degrees"));

    pantilt_move_elevation(&panTilt, degrees);
    Serial.println(F("Elevation move completed"));
    
  } else if (strcmp(cmd, "SCAN_I2C") == 0) {
    scanI2C();
  }
}

// ------------------ Setup & Loop ------------------

void setup() {
  Wire.begin();
  Serial.begin(115200);
  delay(1000);

  Serial.println(F(""));
  Serial.println(F("======================================================================"));
  Serial.println(F("==================== Satellite Tracker Initialization ================"));
  Serial.println(F("======================================================================"));
  Serial.println(F(""));

  // Initialize pan-tilt system
  Serial.println(F(""));
  Serial.println(F("----------------------------------------------------------------------"));
  Serial.println(F("---------------------- Pan-Tilt System Init -------------------------"));
  Serial.println(F("----------------------------------------------------------------------"));

  
  pantilt_init(&panTilt, AZ_STEP_PIN, AZ_DIR_PIN, EL_STEP_PIN, EL_DIR_PIN, 
               FULL_STEP, AZ_GEAR_RATIO, EL_GEAR_RATIO,false,true);
  Serial.println(F("Pan-Tilt system initialized"));

  Serial.println(F(""));
  Serial.println(F("----------------------------------------------------------------------"));
  Serial.println(F("----------------------- MPU6050 Configuration ------------------------"));
  Serial.println(F("----------------------------------------------------------------------"));

  // Initialize MPU6050
  mpu6050_init();

  Serial.println(F(""));
  Serial.println(F("----------------------------------------------------------------------"));
  Serial.println(F("---------------------- QMC5883P Configuration -----------------------"));
  Serial.println(F("----------------------------------------------------------------------"));

  // Initialize QMC5883P
  qmc5883p_init(&magConfig);

  Serial.println(F(""));
  Serial.println(F("======================================================================"));
  Serial.println(F("==================== Initialization Complete ========================="));
  Serial.println(F("======================================================================"));
  Serial.println(F(""));

  delay(500);
}

void loop() {
  if (Serial.available()) {
    static char cmdBuffer[64];
    int len = 0;
    
    // Read command into buffer
    while (Serial.available() && len < 63) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') break;
      cmdBuffer[len++] = c;
      delay(1);
    }
    cmdBuffer[len] = '\0';
    
    if (len > 0) {
      parse_command(cmdBuffer);
    }
  }
}
