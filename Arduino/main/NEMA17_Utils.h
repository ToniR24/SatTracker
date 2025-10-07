#ifndef NEMA17_UTILS_H
#define NEMA17_UTILS_H

#include <Arduino.h>

// ------------------ Stepper Motor Configuration Structure ------------------
struct StepperMotor {
  int stepPin;              // Step pin
  int dirPin;               // Direction pin
  float fullStepAngle;      // Full step angle in degrees (typically 1.8°)
  float gearRatio;          // Gear ratio (output/input)
  float degPerStep;         // Degrees per step after gear reduction
  bool invertDirection;     // Invert direction signal (true = inverted)
};

// ------------------ Stepper Motor Control Functions ------------------

/**
 * Initialize a stepper motor structure
 * @param motor Pointer to stepper motor structure
 * @param stepPin Step control pin
 * @param dirPin Direction control pin
 * @param fullStepAngle Full step angle in degrees
 * @param gearRatio Gear ratio (small/large)
 * @param invertDirection Invert direction signal (default: false)
 */
void stepper_init(StepperMotor* motor, int stepPin, int dirPin, float fullStepAngle, float gearRatio, bool invertDirection = false) {
  motor->stepPin = stepPin;
  motor->dirPin = dirPin;
  motor->fullStepAngle = fullStepAngle;
  motor->gearRatio = gearRatio;
  motor->degPerStep = fullStepAngle * gearRatio;
  motor->invertDirection = invertDirection;

  pinMode(stepPin, OUTPUT);
  pinMode(dirPin, OUTPUT);
}

/**
 * Generate a single step pulse
 * @param stepPin Step pin to pulse
 */
void stepper_step_pulse(int stepPin) {
  digitalWrite(stepPin, HIGH);
  delayMicroseconds(10);   // pulse width
  digitalWrite(stepPin, LOW);
  delayMicroseconds(10);
}

/**
 * Smoothstep interpolation function for acceleration profile
 * @param t Time parameter (0.0 to 1.0)
 * @return Smoothstep value (0.0 to 1.0)
 */
float stepper_smoothstep(float t) {
  if (t <= 0.0) return 0.0;
  if (t >= 1.0) return 1.0;
  return t * t * (3.0 - 2.0 * t); // 3t^2 - 2t^3
}

/**
 * Move stepper motor with acceleration profile
 * @param motor Pointer to stepper motor structure
 * @param steps Number of steps to move
 * @param dir Direction (HIGH or LOW)
 * @param accelSteps Number of steps for acceleration/deceleration
 * @param minDelay Minimum delay in microseconds (max speed)
 * @param maxDelay Maximum delay in microseconds (min speed)
 */
void stepper_move(const StepperMotor* motor, int steps, int dir, int accelSteps, unsigned long minDelay, unsigned long maxDelay) {
  // Adjust acceleration if movement is too short
  if (accelSteps * 2 > steps) accelSteps = steps / 2;

  int cruiseSteps = steps - 2 * accelSteps;
  unsigned long delay_us;

  digitalWrite(motor->dirPin, dir); // Set direction

  // Acceleration Phase
  for (int i = 0; i < accelSteps; i++) {
    float t = (i + 1.0) / accelSteps;
    float s = stepper_smoothstep(t);
    delay_us = (unsigned long)(maxDelay - s * (maxDelay - minDelay));
    stepper_step_pulse(motor->stepPin);
    delayMicroseconds(delay_us);
  }

  // Constant Speed Phase
  for (int i = 0; i < cruiseSteps; i++) {
    stepper_step_pulse(motor->stepPin);
    delayMicroseconds(minDelay);
  }

  // Deceleration Phase
  for (int i = 0; i < accelSteps; i++) {
    float t = (i + 1.0) / accelSteps;
    float s = stepper_smoothstep(t);
    delay_us = (unsigned long)(minDelay + s * (maxDelay - minDelay));
    stepper_step_pulse(motor->stepPin);
    delayMicroseconds(delay_us);
  }
}

/**
 * Move stepper motor by degrees
 * @param motor Pointer to stepper motor structure
 * @param degrees Degrees to move (positive or negative)
 * @param accelSteps Number of steps for acceleration/deceleration
 * @param minDelay Minimum delay in microseconds (max speed)
 * @param maxDelay Maximum delay in microseconds (min speed)
 */
void stepper_move_degrees(const StepperMotor* motor, float degrees, int accelSteps = 40, unsigned long minDelay = 1000, unsigned long maxDelay = 2000) {
  int dir;
  
  // Determine direction based on sign and inversion setting
  if (degrees < 0) {
    dir = motor->invertDirection ? HIGH : LOW;
    degrees = -degrees;
  } else {
    dir = motor->invertDirection ? LOW : HIGH;
  }

  // Calculate number of steps
  int steps = round(degrees / motor->degPerStep);

  // Move the motor
  stepper_move(motor, steps, dir, accelSteps, minDelay, maxDelay);
}

#endif // NEMA17_UTILS_H

