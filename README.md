# SatTracker: 3D-Printed Automated Structure for Satellite Tracking

## Motivation
Satellite communication and tracking systems are essential for modern research, IoT, and educational applications.  
SatTracker was developed as a personal project to create a **dual-axis antenna tracking system**, capable of orienting an antenna toward a moving satellite using real-time orbital data.  

The objective was to combine **low-level embedded control (Arduino Nano)** with **high-level logic (Python)** to build a compact, modular, and affordable system suitable for both experimentation and teaching purposes.

---

## Project Overview
**SatTracker** is a **3D-printed, dual-axis antenna tracking platform** controlled via Arduino and Python.  
It automatically adjusts azimuth and elevation angles to follow the position of an orbiting satellite based on TLE (Two-Line Element) data.  

Main features include:
- Dual-axis (azimuth/elevation) motion using NEMA 17 stepper motors  
- Satellite position prediction through Python  
- Serial communication between Arduino and Python for control and feedback  
- Integration of IMU sensors (MPU6050 + QMC5883P) for orientation and calibration  
- Fully 3D-printed mechanical structure reused from an open-source project  

---

## Bill of Materials (BOM)

| Component | Model / Description | Quantity | Approx. Cost (EUR) |
|------------|--------------------|-----------|--------------------|
| Microcontroller | Arduino Nano (clone) | 1 | €3 |
| Gyroscope & Accelerometer & Magnetometer | GY-87 | 1 | €3 |
| Stepper Motors | NEMA 17 | 2 | €18 |
| Stepper Motor Drivers | A4988 | 2 | €3 |
| Bearings, Bolts & Nuts | — | — | €3 |
| Wiring & Connectors | Jumper wires, Dupont cables, power lines | — | €5 |
| Filament | ~300 g PLA | — | €5 |
| Soldering Material | Solder, flux, wires | — | €3 |


**Estimated total cost:** ≈ **€45**

---

## Circuit Design and Integration Issues

### General Design
The control system connects the Arduino Nano to both stepper motor drivers and the IMU sensors via standard interfaces:
- NEMA 17 motors are driven using step/direction drivers (A4988).  
- The MPU6050 and QMC5883P sensors are connected to the Arduino via the I²C bus.  
- Power for the motors and logic is provided separately, sharing a common ground.

```
                  +------------------+
                  |   Arduino Nano   |
                  |                  |
  |-------------->| STEP X (D2)      |
  |   |---------->| DIR X  (D3)      |
  |   |  |------->| STEP Y (D4)      |
  |   |  |  |---->| DIR Y  (D5)      |
  |   |  |  |     |        SDA (A4)  +---------------|
  |   |  |  |     |        SCL (A5)  +----------|    |
  |   |  |  |     +------------------+          |    |
  |   |  |  ------------|                       |    |
  |   |  -----------|   |                       |    |
  |   |             |   |                       |    |
+-+---+---+      +--+---+--+                 +--+----+--+
| A4988   |      | A4988   |                 |  GY-87   |
| Driver  |      | Driver  |                 |  10DOF   |
| X Motor |      | Y Motor |                 | (MPU6050,|
+----+----+      +----+----+                 |  QMC5883)|
     |                |                      +----------+
+----+----+      +----+----+
| NEMA17  |      | NEMA17  |
|  X axis |      |  Y axis |
+---------+      +---------+
```

### Notable Hardware Issues
1. **QMC5883P Orientation**  
   The magnetometer (QMC5883P) is rotated relative to the axis markings on the PCB.  
   Axis remapping and calibration are required to obtain correct heading measurements.

2. **I²C Master Bypass Requirement**  
   The magnetometer may be connected internally through the MPU6050’s auxiliary I²C bus.  
   To communicate directly with the magnetometer, **I²C master bypass mode** on the MPU6050 must be enabled.

3. **Power Stability**  
   Stepper motors draw significant current during acceleration.  
   A **dedicated 12 V power supply** for the motors and a **separate regulated 5 V** line for the Arduino logic are recommended.

---

## System Architecture
```
+---------------------------+
|       Python Layer        |
|  - Satellite prediction   |
|  - Serial communication   |
|  - Tracking control       |
+---------------------------+
              |
      Serial (USB)
              |
+-------------v-------------+
|       Arduino Layer       |
|  - Stepper control        |
|  - Sensor acquisition     |
|  - Data feedback          |
+---------------------------+
              |
        I²C / Digital Pins
              |
+-------------v-------------+
|     Sensors & Actuators   |
|  - MPU6050 (IMU)          |
|  - QMC5883P (Magnetometer)|
|  - NEMA 17 Motors         |
+---------------------------+
```

---

## Prototype Images
**Prototype Placeholder**  
![Prototype Photo](images/prototype_photo.png)

---

## Software Overview

**Arduino firmware**
- Handles real-time stepper motor control through step/direction pulses.  
- Acquires orientation data from the MPU6050 and QMC5883P sensors.  
- Communicates with the Python host via serial protocol.  

**Python software**
- Predicts satellite positions using TLE data.  
- Sends target azimuth/elevation commands to the Arduino.  
- Logs telemetry and enables manual or automatic control.

---

## Calibration and Testing
In this project, calibration is a corner stone. Even though the IMU is used only to place the antenna completely flat and pointing to north before starting the satellite tracking, a calibration is hardly required.The magnetometer is very sensitive, to artificial magnetic fields, and it is placed relatively close to two NEMA 17 steppers. 

The Arduino code has a calibration routine, which is composed of two steps:
1. Place the antenna totally flat (pitch = 0);
2. Rotate in the azimuth direction, taking measurement. 
3. Once a full rotation is done, the offset (Hard-iron), and the scale (Soft-iron) is computed.
4. Calibration corrections are sent back to the Arduino Nano, for it to be able to use them.

---

## Project Folder Structure
```
SatTracker/
├── arduino/
│   ├── SatTracker.ino
│   ├── src/
│   └── lib/
├── python/
│   ├── main.py
│   ├── tracker/
│   └── requirements.txt
├── documents/
│   ├── datasheets/
│   └── design_notes.pdf
├── images/
│   ├── circuit_schematic.png
│   ├── system_architecture.png
│   └── prototype_photo.png
└── README.md
```
---

## Future Work
- Include orbit propagation routines to point antenna automatically based on TLE files.  
- Custom PCB design to improve cabling.

---

## Acknowledgments
The 3D-printed structure used in this project was derived from [Thingiverse Project #4316563](https://www.thingiverse.com/thing:4316563), designed by isaac879.  
Thanks also to the open-source community for providing tools, libraries, and documentation that made this work possible.

---

## License
This project is licensed under the **GNU General Public License v3 (GPLv3)** with an additional **Non-Commercial Use Clause**.  
Commercial use or redistribution for profit is not permitted without the author’s consent.  
See the [LICENSE](./LICENSE) file for full details.