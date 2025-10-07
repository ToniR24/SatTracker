// ------------------ Motor Pins ------------------
const int azStepPin = 4;
const int azDirPin  = 5;
const int elStepPin = 2;
const int elDirPin  = 3;

// ------------------ Stepper Parameters ------------------
const float fullStep = 1.8; // degrees per full step

// ------------------ Gear Ratios ------------------
const float azGearRatio = 17.0 / 144.0;  // azimuth small/large gear ratio
const float elGearRatio = 21.0 / 64.0;   // elevation small/large gear ratio

// ------------------ Step Pulse Function ------------------
void stepMotor(int stepPin) {
  digitalWrite(stepPin, HIGH);
  delayMicroseconds(10);   // pulse width
  digitalWrite(stepPin, LOW);
  delayMicroseconds(10);
}

// ------------------ Smoothstep Function ------------------
float smoothstep(float t) {
  if (t <= 0.0) return 0.0;
  if (t >= 1.0) return 1.0;
  return t * t * (3.0 - 2.0 * t); // 3t^2 - 2t^3
}

// ------------------ Generic Stepper Move Function ------------------
void moveStepper(int stepPin, int dirPin, int steps, int dir, int accelSteps, unsigned long minDelay, unsigned long maxDelay) {
  if (accelSteps * 2 > steps) accelSteps = steps / 2; // triangular profile if short

  int cruiseSteps = steps - 2 * accelSteps;
  unsigned long delay_us;

  digitalWrite(dirPin, dir); // set direction

  // ---------- Acceleration Phase ----------
  for (int i = 0; i < accelSteps; i++) {
    float t = (i + 1.0) / accelSteps;
    float s = smoothstep(t);
    delay_us = (unsigned long)(maxDelay - s * (maxDelay - minDelay));
    stepMotor(stepPin);
    delayMicroseconds(delay_us);
  }

  // ---------- Constant Speed Phase ----------
  for (int i = 0; i < cruiseSteps; i++) {
    stepMotor(stepPin);
    delayMicroseconds(minDelay);
  }

  // ---------- Deceleration Phase ----------
  for (int i = 0; i < accelSteps; i++) {
    float t = (i + 1.0) / accelSteps;
    float s = smoothstep(t);
    delay_us = (unsigned long)(minDelay + s * (maxDelay - minDelay));
    stepMotor(stepPin);
    delayMicroseconds(delay_us);
  }
}

// ------------------ Azimuth/Elevation Wrappers (Degrees) ------------------
void moveAzimuthDeg(float degrees, int accelSteps = 40, unsigned long minDelay = 1000, unsigned long maxDelay = 2000) {
  // Calculate step degrees including gear ratio
  int dir;
  if (degrees <0){
    dir = LOW;
  }else{
    dir = HIGH;
  }
  float stepDeg = fullStep * azGearRatio;
  int steps = round(degrees / stepDeg);  // number of steps to move
  moveStepper(azStepPin, azDirPin, steps, dir, accelSteps, minDelay, maxDelay);
}

void moveElevationDeg(float degrees, int accelSteps = 40, unsigned long minDelay = 1000, unsigned long maxDelay = 2000) {
  int dir;
  if (degrees < 0){
    dir = HIGH;
  }else{
    dir = LOW;
  }
  float stepDeg = fullStep * elGearRatio;
  int steps = round(degrees / stepDeg);
  moveStepper(elStepPin, elDirPin, steps, dir, accelSteps, minDelay, maxDelay);
}

// ------------------ Arduino Setup ------------------
void setup() {
  pinMode(azStepPin, OUTPUT);
  pinMode(azDirPin, OUTPUT);
  pinMode(elStepPin, OUTPUT);
  pinMode(elDirPin, OUTPUT);

  Serial.begin(115200);
  delay(1000);
  Serial.println("Stepper system ready");
  delay(5000);
}

// ------------------ Arduino Main Loop ------------------
void loop() {
  // ---------- Move Elevation +90 degrees ----------
  Serial.println("Elevation +90°");
  moveElevationDeg(90.0);
  delay(2000);

  // ---------- Move Elevation -90 degrees ----------
  Serial.println("Elevation -90°");
  moveElevationDeg(-90.0);
  delay(2000);

  // ---------- Move Azimuth +90 degrees ----------
  Serial.println("Azimuth +90°");
  moveAzimuthDeg(90.0);
  delay(2000);

  // ---------- Move Azimuth -90 degrees ----------
  Serial.println("Azimuth -90°");
  moveAzimuthDeg(-90.0);
  delay(5000);
}