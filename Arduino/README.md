# Arduino Code Structure - Satellite Tracker

This directory contains the modular Arduino code for the Satellite Tracker project.

## File Structure

```
Arduino/
├── main/
│   ├── I2C_Utils.h           # I2C communication utilities
│   ├── MPU6050_Utils.h       # MPU6050 (accelerometer/gyroscope) utilities
│   ├── QMC5883P_Utils.h      # QMC5883P (magnetometer) utilities
│   ├── NEMA17_Utils.h        # Generic NEMA17 stepper motor utilities
│   ├── PanTilt_Utils.h       # Pan-tilt system specific utilities
│   └── main.ino              # Main satellite tracker program
└── Tests/
    ├── GY-87_Test/
    │   └── GY-87_Test.ino  # Sensor self-test program
    └── NEMA17_Test/
        └── NEMA17_Test.ino # Motor test program
```

## Module Descriptions

### I2C_Utils.h
Core I2C communication functions used by all sensor modules:
- `readReg()` - Read a single register from an I2C device
- `writeReg()` - Write a single register to an I2C device
- `getBit()` - Extract a specific bit from data
- `scanI2C()` - Scan I2C bus and identify active devices

### MPU6050_Utils.h
Complete MPU6050 sensor interface with structures and functions:

**Structures:**
- `MPU6050_Config` - Configuration for accelerometer and gyroscope ranges
- `AccelData` - Accelerometer data (x, y, z in g)
- `GyroData` - Gyroscope data (x, y, z in °/s)
- `OrientationData` - Orientation angles (yaw, pitch, roll in degrees)

**Functions:**
- `mpu6050_init()` - Initialize sensor with WHO_AM_I check and self-tests
- `mpu6050_get_temp_celsius()` - Read temperature in Celsius
- `mpu6050_read_gyro_raw()` - Read raw gyroscope data
- `mpu6050_read_gyro_data()` - Read integrated gyroscope orientation
- `mpu6050_read_accel_raw()` - Read raw accelerometer data
- `mpu6050_read_accel_data()` - Calculate pitch and roll from accelerometer
- `mpu6050_gyro_self_test()` - Perform gyroscope self-test
- `mpu6050_accel_self_test()` - Perform accelerometer self-test

### QMC5883P_Utils.h
Complete QMC5883P magnetometer interface:

**Structures:**
- `QMC5883P_Config` - Configuration including range, calibration, and declination
- `MagData` - Magnetometer data (x, y, z in Gauss)

**Functions:**
- `qmc5883p_init()` - Initialize sensor with Chip ID check and self-test
- `qmc5883p_read_mag_raw()` - Read raw magnetometer data with calibration
- `qmc5883p_read_mag_data()` - Calculate heading (yaw) from magnetometer
- `qmc5883p_mag_self_test()` - Perform magnetometer self-test

### NEMA17_Utils.h
Generic stepper motor control (reusable for any NEMA17 project):

**Structures:**
- `StepperMotor` - Motor configuration with pins, gear ratio, step angle, and direction inversion

**Functions:**
- `stepper_init()` - Initialize a stepper motor with optional direction inversion
- `stepper_step_pulse()` - Generate a single step pulse
- `stepper_smoothstep()` - Smoothstep interpolation for acceleration
- `stepper_move()` - Move motor with acceleration profile
- `stepper_move_degrees()` - Move motor by specific degrees (applies direction inversion)

### PanTilt_Utils.h
Pan-tilt system specific implementation (uses NEMA17_Utils.h):

**Structures:**
- `PanTiltSystem` - Complete pan-tilt system with azimuth and elevation motors

**Functions:**
- `pantilt_init()` - Initialize complete pan-tilt system with optional direction inversion
- `pantilt_move_azimuth()` - Move azimuth (pan) axis
- `pantilt_move_elevation()` - Move elevation (tilt) axis
- `pantilt_move_to()` - Synchronized dual-axis movement
- `pantilt_get_azimuth_degrees()` - Convert steps to degrees
- `pantilt_get_elevation_degrees()` - Convert steps to degrees

## Usage Examples

### Initialize System (main.ino)

```cpp
#include <Wire.h>
#include "I2C_Utils.h"
#include "MPU6050_Utils.h"
#include "QMC5883P_Utils.h"
#include "NEMA17_Utils.h"
#include "PanTilt_Utils.h"

// Configure sensors
QMC5883P_Config magConfig = {
  .range = 30,
  .offset = {138.1, 10.95, -440.25},
  .scale = {0.709, 0.693, 5.332},
  .declination = 1.97,
  .axis_offset = -85.0
};

MPU6050_Config imuConfig = {
  .accel_range = 2,
  .gyro_range = 250
};

PanTiltSystem panTilt;

void setup() {
  Wire.begin();
  Serial.begin(115200);
  
  // Scan I2C bus for devices
  scanI2C();
  
  // Initialize pan-tilt system
  // Optional: Add direction inversion (azInvert, elInvert)
  pantilt_init(&panTilt, AZ_STEP_PIN, AZ_DIR_PIN, 
               EL_STEP_PIN, EL_DIR_PIN, 
               1.8, 17.0/144.0, 21.0/64.0, false, true);
  //           fullStep ↑  azGearRatio ↑  elGearRatio ↑ azInvert ↑ elInvert ↑
  
  // Initialize sensors
  mpu6050_init();
  qmc5883p_init(&magConfig);
}
```

### Using Generic NEMA17 (for other projects)

If you want to use the NEMA17 stepper motor utilities in a different project (e.g., a CNC machine, 3D printer, or robotic arm), you only need to include `NEMA17_Utils.h`:

```cpp
#include "NEMA17_Utils.h"

StepperMotor myMotor;

void setup() {
  // Initialize a single motor
  stepper_init(&myMotor, 2, 3, 1.8, 1.0);  // stepPin=2, dirPin=3, 1.8°, no gear ratio
  
  // Move 90 degrees
  stepper_move_degrees(&myMotor, 90.0);
}
```

### Read Sensor Data

```cpp
// Read accelerometer
float pitch, roll;
mpu6050_read_accel_data(imuConfig.accel_range, &pitch, &roll);

// Read magnetometer heading
float heading;
qmc5883p_read_mag_data(&magConfig, &heading);

// Read temperature
float temp;
mpu6050_get_temp_celsius(&temp);
```

### Move Motors

```cpp
// Move azimuth 45 degrees
pantilt_move_azimuth(&panTilt, 45.0);

// Move elevation -10 degrees
pantilt_move_elevation(&panTilt, -10.0);

// Custom acceleration profile
pantilt_move_azimuth(&panTilt, 90.0, 50, 800, 2500);
```

## Serial Commands

The `main.ino` supports the following serial commands:

- `GET_CALIBRATION` - Perform magnetometer calibration sweep (outputs raw data)
- `SET_CALIBRATION offsetX,offsetY,offsetZ,scaleX,scaleY,scaleZ` - Set magnetometer calibration parameters
- `HOME` - Find home position (zero pitch and yaw)
- `GET_ACCEL_PITCH` - Get current pitch from accelerometer
- `START` - Start continuous magnetometer data transmission (stop with `STOP` or `END`)
- `GET_HEADING` - Get current heading from magnetometer
- `MV_AZ <degrees>` - Move azimuth by degrees (e.g., `MV_AZ 45.5`)
- `MV_EL <degrees>` - Move elevation by degrees (e.g., `MV_EL -10.2`)
- `SCAN_I2C` - Scan and display all I2C devices on the bus

## Python API

The satellite tracker can be controlled from Python using serial communication. This allows for automated calibration, satellite tracking, and data acquisition.

### Basic Setup

```python
import serial
import time

# Connect to Arduino
ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=1)  # Linux/Mac
# ser = serial.Serial('COM3', 115200, timeout=1)        # Windows

time.sleep(2)  # Wait for Arduino to initialize
```

### Magnetometer Calibration

**Step 1: Collect calibration data**
```python
def get_calibration_data():
    """Perform 360° sweep and collect magnetometer data"""
    ser.write(b'GET_CALIBRATION\n')
    data = []
    
    while True:
        line = ser.readline().decode().strip()
        if line == "END":
            break
        if ',' in line:
            x, y, z = map(float, line.split(','))
            data.append([x, y, z])
    
    return data

raw_data = get_calibration_data()
```

**Step 2: Calculate calibration parameters**
```python
import numpy as np

def calculate_calibration(data):
    """Calculate hard-iron and soft-iron calibration"""
    data = np.array(data)
    
    # Hard-iron calibration (offset)
    offset = (data.max(axis=0) + data.min(axis=0)) / 2
    
    # Soft-iron calibration (scale)
    data_centered = data - offset
    avg_radius = np.mean([data_centered.max(axis=0) - data_centered.min(axis=0)])
    scale = avg_radius / (data_centered.max(axis=0) - data_centered.min(axis=0))
    
    return offset, scale

offset, scale = calculate_calibration(raw_data)
print(f"Offset: {offset}")
print(f"Scale: {scale}")
```

**Step 3: Apply calibration to Arduino**
```python
def set_calibration(offset, scale):
    """Send calibration parameters to Arduino"""
    cmd = f"SET_CALIBRATION {offset[0]},{offset[1]},{offset[2]},{scale[0]},{scale[1]},{scale[2]}\n"
    ser.write(cmd.encode())
    
    response = ser.readline().decode().strip()
    if response == "OK":
        print("Calibration applied successfully")
        # Read confirmation
        print(ser.readline().decode().strip())  # Offset line
        print(ser.readline().decode().strip())  # Scale line
    else:
        print(f"Error: {response}")

set_calibration(offset, scale)
```

### Motor Control

```python
def move_azimuth(degrees):
    """Move azimuth (pan) by degrees"""
    ser.write(f'MV_AZ {degrees}\n'.encode())
    # Read response
    while True:
        line = ser.readline().decode().strip()
        if "completed" in line:
            break
        print(line)

def move_elevation(degrees):
    """Move elevation (tilt) by degrees"""
    ser.write(f'MV_EL {degrees}\n'.encode())
    # Read response
    while True:
        line = ser.readline().decode().strip()
        if "completed" in line:
            break
        print(line)

# Example: Move to position
move_azimuth(45.0)
move_elevation(30.0)
```

### Get Heading

```python
def get_heading():
    """Get current heading from magnetometer"""
    ser.write(b'GET_HEADING\n')
    response = ser.readline().decode().strip()
    
    if "Heading:" in response:
        heading = float(response.split(":")[1].strip())
        return heading
    return None

heading = get_heading()
print(f"Current heading: {heading}°")
```

### Home Position

```python
def find_home():
    """Find home position (zero pitch and yaw)"""
    ser.write(b'HOME\n')
    print("Finding home position...")
    # This command doesn't send completion message
    time.sleep(5)  # Wait for homing to complete

find_home()
```

### Continuous Data Streaming

```python
def stream_magnetometer(duration=10):
    """Stream magnetometer data for specified duration"""
    ser.write(b'START\n')
    print(ser.readline().decode().strip())  # Read start message
    
    start_time = time.time()
    data = []
    
    while time.time() - start_time < duration:
        line = ser.readline().decode().strip()
        if ',' in line:
            x, y, z = map(float, line.split(','))
            data.append([x, y, z])
            print(f"X: {x:.2f}, Y: {y:.2f}, Z: {z:.2f}")
    
    # Stop streaming
    ser.write(b'STOP\n')
    print(ser.readline().decode().strip())  # Read END message
    
    return data

mag_data = stream_magnetometer(duration=5)
```

### Complete Example

```python
import serial
import time
import numpy as np

class SatelliteTracker:
    def __init__(self, port, baudrate=115200):
        self.ser = serial.Serial(port, baudrate, timeout=1)
        time.sleep(2)
    
    def send_command(self, cmd):
        self.ser.write(f"{cmd}\n".encode())
    
    def calibrate_magnetometer(self):
        # Collect data
        print("Starting calibration sweep...")
        self.send_command('GET_CALIBRATION')
        data = []
        
        while True:
            line = self.ser.readline().decode().strip()
            if line == "END":
                break
            if ',' in line:
                data.append(list(map(float, line.split(','))))
        
        # Calculate calibration
        data = np.array(data)
        offset = (data.max(axis=0) + data.min(axis=0)) / 2
        data_centered = data - offset
        avg_radius = np.mean([data_centered.max(axis=0) - data_centered.min(axis=0)])
        scale = avg_radius / (data_centered.max(axis=0) - data_centered.min(axis=0))
        
        # Apply calibration
        cmd = f"SET_CALIBRATION {offset[0]},{offset[1]},{offset[2]},{scale[0]},{scale[1]},{scale[2]}"
        self.send_command(cmd)
        
        response = self.ser.readline().decode().strip()
        print(response)
        
        return offset, scale
    
    def move_to(self, az, el):
        self.send_command(f'MV_AZ {az}')
        time.sleep(0.1)
        self.send_command(f'MV_EL {el}')
    
    def close(self):
        self.ser.close()

# Usage
tracker = SatelliteTracker('/dev/ttyUSB0')
offset, scale = tracker.calibrate_magnetometer()
tracker.move_to(45, 30)
tracker.close()
```

## Testing

### GY-87 Sensor Test
Run `Tests/GY-87_Test/GY-87_Test.ino` to:
- Check WHO_AM_I/Chip ID registers
- Perform accelerometer self-test
- Perform gyroscope self-test
- Perform magnetometer self-test

### NEMA17 Motor Test
Run `Tests/NEMA17_Test/NEMA17_Test.ino` to test motor movement.

## Benefits of Modular Structure

1. **Code Reusability** - Utility headers can be used across multiple sketches
   - `NEMA17_Utils.h` can be used in ANY stepper motor project
   - `PanTilt_Utils.h` is specific to this pan-tilt application
2. **Better Organization** - Clear separation of concerns
   - Generic stepper control vs. application-specific pan-tilt logic
3. **Easier Maintenance** - Changes to sensor interface only require updating one file
4. **Type Safety** - Structures provide better type checking
5. **Documentation** - Each module is self-contained with clear function signatures
6. **Testing** - Individual components can be tested independently
7. **Portability** - Generic modules like `NEMA17_Utils.h` can be copied to other projects

## Migration Notes

- The original `main.ino` remains unchanged for reference
- `main_modular.ino` is the new modular version with the same functionality
- All test programs have been updated to use the new utility headers
- No changes to wiring or hardware configuration required
