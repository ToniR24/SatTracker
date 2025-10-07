#ifndef PANTILT_UTILS_H
#define PANTILT_UTILS_H

#include <Arduino.h>
#include "NEMA17_Utils.h"

// ------------------ Pan-Tilt System Structure ------------------
struct PanTiltSystem {
  StepperMotor azimuth;     // Azimuth (pan) motor
  StepperMotor elevation;   // Elevation (tilt) motor
};

// ------------------ Pan-Tilt System Functions ------------------

/**
 * Initialize pan-tilt system
 * @param system Pointer to pan-tilt system structure
 * @param azStepPin Azimuth step pin
 * @param azDirPin Azimuth direction pin
 * @param elStepPin Elevation step pin
 * @param elDirPin Elevation direction pin
 * @param fullStepAngle Full step angle in degrees
 * @param azGearRatio Azimuth gear ratio
 * @param elGearRatio Elevation gear ratio
 * @param azInvertDir Invert azimuth direction (default: false)
 * @param elInvertDir Invert elevation direction (default: false)
 */
void pantilt_init(PanTiltSystem* system, int azStepPin, int azDirPin, int elStepPin, int elDirPin, 
                  float fullStepAngle, float azGearRatio, float elGearRatio,
                  bool azInvertDir = false, bool elInvertDir = false) {
  stepper_init(&system->azimuth, azStepPin, azDirPin, fullStepAngle, azGearRatio, azInvertDir);
  stepper_init(&system->elevation, elStepPin, elDirPin, fullStepAngle, elGearRatio, elInvertDir);
}

/**
 * Move azimuth (pan) by degrees
 * @param system Pointer to pan-tilt system
 * @param degrees Degrees to move
 * @param accelSteps Acceleration steps
 * @param minDelay Min delay in microseconds
 * @param maxDelay Max delay in microseconds
 */
void pantilt_move_azimuth(const PanTiltSystem* system, float degrees, int accelSteps = 40, 
                          unsigned long minDelay = 1000, unsigned long maxDelay = 2000) {
  stepper_move_degrees(&system->azimuth, degrees, accelSteps, minDelay, maxDelay);
}

/**
 * Move elevation (tilt) by degrees
 * @param system Pointer to pan-tilt system
 * @param degrees Degrees to move
 * @param accelSteps Acceleration steps
 * @param minDelay Min delay in microseconds
 * @param maxDelay Max delay in microseconds
 */
void pantilt_move_elevation(const PanTiltSystem* system, float degrees, int accelSteps = 40, 
                            unsigned long minDelay = 1000, unsigned long maxDelay = 2000) {
  // Note: Elevation direction might be inverted depending on mechanical setup
  stepper_move_degrees(&system->elevation, -degrees, accelSteps, minDelay, maxDelay);
}

/**
 * Move both azimuth and elevation simultaneously to a target position
 * @param system Pointer to pan-tilt system
 * @param azDegrees Azimuth degrees to move
 * @param elDegrees Elevation degrees to move
 * @param accelSteps Acceleration steps
 * @param minDelay Min delay in microseconds
 * @param maxDelay Max delay in microseconds
 */
void pantilt_move_to(const PanTiltSystem* system, float azDegrees, float elDegrees, 
                     int accelSteps = 40, unsigned long minDelay = 1000, unsigned long maxDelay = 2000) {
  // Calculate steps for each axis
  int azDir = (azDegrees < 0) ? LOW : HIGH;
  int elDir = (elDegrees < 0) ? HIGH : LOW;  // Inverted for elevation
  
  float absAzDegrees = abs(azDegrees);
  float absElDegrees = abs(elDegrees);
  
  int azSteps = round(absAzDegrees / system->azimuth.degPerStep);
  int elSteps = round(absElDegrees / system->elevation.degPerStep);
  
  // Find the maximum steps to synchronize movement
  int maxSteps = max(azSteps, elSteps);
  
  if (maxSteps == 0) return; // No movement needed
  
  // Adjust acceleration
  if (accelSteps * 2 > maxSteps) accelSteps = maxSteps / 2;
  
  int cruiseSteps = maxSteps - 2 * accelSteps;
  
  // Set directions
  digitalWrite(system->azimuth.dirPin, azDir);
  digitalWrite(system->elevation.dirPin, elDir);
  
  // Bresenham-like algorithm for synchronized multi-axis movement
  int azError = maxSteps / 2;
  int elError = maxSteps / 2;
  
  for (int step = 0; step < maxSteps; step++) {
    // Calculate delay based on acceleration profile
    unsigned long delay_us;
    if (step < accelSteps) {
      // Acceleration phase
      float t = (step + 1.0) / accelSteps;
      float s = stepper_smoothstep(t);
      delay_us = (unsigned long)(maxDelay - s * (maxDelay - minDelay));
    } else if (step < accelSteps + cruiseSteps) {
      // Cruise phase
      delay_us = minDelay;
    } else {
      // Deceleration phase
      int decelStep = step - accelSteps - cruiseSteps;
      float t = (decelStep + 1.0) / accelSteps;
      float s = stepper_smoothstep(t);
      delay_us = (unsigned long)(minDelay + s * (maxDelay - minDelay));
    }
    
    // Step azimuth motor if needed
    azError -= azSteps;
    if (azError < 0) {
      stepper_step_pulse(system->azimuth.stepPin);
      azError += maxSteps;
    }
    
    // Step elevation motor if needed
    elError -= elSteps;
    if (elError < 0) {
      stepper_step_pulse(system->elevation.stepPin);
      elError += maxSteps;
    }
    
    delayMicroseconds(delay_us);
  }
}

/**
 * Get current step position of azimuth motor
 * Note: This requires tracking position in your main code
 * @param system Pointer to pan-tilt system
 * @return Current azimuth position in degrees (requires external position tracking)
 */
float pantilt_get_azimuth_degrees(const PanTiltSystem* system, long currentSteps) {
  return currentSteps * system->azimuth.degPerStep;
}

/**
 * Get current step position of elevation motor
 * Note: This requires tracking position in your main code
 * @param system Pointer to pan-tilt system
 * @return Current elevation position in degrees (requires external position tracking)
 */
float pantilt_get_elevation_degrees(const PanTiltSystem* system, long currentSteps) {
  return currentSteps * system->elevation.degPerStep;
}

#endif // PANTILT_UTILS_H
