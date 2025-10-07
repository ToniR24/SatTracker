#include <Wire.h>
#include "../../I2C_Utils.h"
#include "../../MPU6050_Utils.h"
#include "../../QMC5883P_Utils.h"

// Test configuration
QMC5883P_Config magConfig = {
  .range = 30,
  .offset = {0, 0, 0},
  .scale = {1.0, 1.0, 1.0},
  .declination = 0,
  .axis_offset = 0
};
// Note: Self-test functions are now in the utility headers

void setup() {
  Wire.begin();
  Serial.begin(115200);
  delay(1000);

  Serial.println("");
  Serial.println("======================================================================");
  Serial.println("==================== GY-87 Sensor Self-Test ==========================");
  Serial.println("======================================================================");

  Serial.println("");
  Serial.println("----------------------------------------------------------------------");
  Serial.println("----------------------- MPU6050 Configuration ------------------------");
  Serial.println("----------------------------------------------------------------------");

  // Initialize and test MPU6050
  mpu6050_init();

  Serial.println("");
  Serial.println("----------------------------------------------------------------------");
  Serial.println("---------------------- QMC5883P Configuration -----------------------");
  Serial.println("----------------------------------------------------------------------");

  // Initialize and test QMC5883P
  qmc5883p_init(&magConfig);

  Serial.println("");
  Serial.println("======================================================================");
  Serial.println("====================== Self-Test Complete ============================");
  Serial.println("======================================================================");
  Serial.println("");

  delay(5000);
}

void loop() {
  // Empty loop - all testing is done in setup
}
