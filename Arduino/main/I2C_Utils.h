#ifndef I2C_UTILS_H
#define I2C_UTILS_H

#include <Arduino.h>
#include <Wire.h>

// ------------------ I2C Communication Functions ------------------

/**
 * Read a single register from an I2C device
 * @param dev Device I2C address
 * @param reg Register address to read
 * @return Register value, or 0xFF/0xFE on error
 */
uint8_t readReg(uint8_t dev, uint8_t reg) {
  Wire.beginTransmission(dev);
  Wire.write(reg);
  uint8_t err = Wire.endTransmission(false); // restart
  if (err) {
    Serial.print("endTransmission(false) error: ");
    Serial.println(err);
    return 0xFF;
  }
  Wire.requestFrom((uint8_t)dev, (uint8_t)1);
  if (Wire.available()) return Wire.read();
  Serial.println("No data on readReg()");
  return 0xFE;
}

/**
 * Write a single register to an I2C device
 * @param dev Device I2C address
 * @param reg Register address to write
 * @param val Value to write
 * @return true on success, false on error
 */
bool writeReg(uint8_t dev, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(dev);
  Wire.write(reg);
  Wire.write(val);
  uint8_t err = Wire.endTransmission(); // send stop
  if (err) {
    Serial.print("writeReg() error (endTransmission): ");
    Serial.println(err);
    return false;
  }
  return true;
}

/**
 * Get a specific bit from data
 * @param data Data value
 * @param bitPos Bit position (0-31)
 * @return true if bit is set, false otherwise
 */
bool getBit(uint32_t data, uint8_t bitPos) {
  return (data >> bitPos) & 0x01;
}

/**
 * Scan I2C bus for active devices
 * Prints all found devices to Serial
 * @return Number of devices found
 */
uint8_t scanI2C() {
  byte error, address;
  uint8_t deviceCount = 0;

  Serial.println("Scanning I2C bus...");
  Serial.println("--------------------------------------------------");

  for (address = 1; address < 127; address++) {
    // Try to begin transmission to this address
    Wire.beginTransmission(address);
    error = Wire.endTransmission();

    if (error == 0) {
      // Device found
      Serial.print("I2C device found at address 0x");
      if (address < 16) Serial.print("0");
      Serial.print(address, HEX);
      
      // Try to identify common devices
      Serial.print(" (");
      switch (address) {
        case 0x68:
          Serial.print("MPU6050/MPU9250");
          break;
        case 0x69:
          Serial.print("MPU6050/MPU9250 (ALT)");
          break;
        case 0x2C:
          Serial.print("QMC5883P");
          break;
        case 0x0D:
          Serial.print("QMC5883L");
          break;
        case 0x1E:
          Serial.print("HMC5883L");
          break;
        case 0x77:
          Serial.print("BMP280/BME280");
          break;
        case 0x76:
          Serial.print("BMP280/BME280 (ALT)");
          break;
        case 0x27:
          Serial.print("LCD Display");
          break;
        case 0x3C:
          Serial.print("OLED Display");
          break;
        case 0x3D:
          Serial.print("OLED Display (ALT)");
          break;
        case 0x48:
          Serial.print("ADS1115/PCF8591");
          break;
        case 0x50:
          Serial.print("EEPROM");
          break;
        case 0x57:
          Serial.print("EEPROM (ALT)");
          break;
        default:
          Serial.print("Unknown device");
          break;
      }
      Serial.println(")");
      
      deviceCount++;
    } else if (error == 4) {
      // Unknown error
      Serial.print("Unknown error at address 0x");
      if (address < 16) Serial.print("0");
      Serial.println(address, HEX);
    }
  }

  Serial.println("--------------------------------------------------");
  if (deviceCount == 0) {
    Serial.println("No I2C devices found!");
  } else {
    Serial.print("Found ");
    Serial.print(deviceCount);
    Serial.println(" device(s)");
  }
  Serial.println("--------------------------------------------------");

  return deviceCount;
}

#endif // I2C_UTILS_H
