
#include <Wire.h>

#include <MPU6050.h>

#include <LiquidCrystal.h>

// LCD keypad shield pins
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);  // RS, E, D4, D5, D6, D7

// L298N motor driver pins (chosen to avoid the pins the shield uses)
const int ENA = 3;
const int IN1 = A1;    // Right motor direction
const int IN2 = A3;
const int ENB = 11;
const int IN3 = 1;   // Left motor direction
const int IN4 = A2;

// IR sensors
const int SENSOR_LEFT  = 13;
const int SENSOR_RIGHT = 12;
const bool LINE_IS_HIGH1 = true;  
const bool LINE_IS_HIGH2 = false;

// Encoder
const int ENCODER_PIN = 2;               // must be pin 2 or 3 (interrupt pins)
const int TICKS_PER_REV = 82;
const float WHEEL_DIAMETER_CM = 6.5;     // MEASURE YOUR WHEEL and change this
volatile unsigned long ticks = 0;


//MPU 6050 and angles
MPU6050 mpu;

float tiltF = 0;                  // filtered tilt reading (degrees)
float tiltBase = 0;               // tilt when the car is on flat ground
float gyroZoffset = 0;            // gyro Z drift, measured at start-up

// ramp settings (tune these on your ramp)
const float RAMP_ANGLE = 8.0;          // tilt above this = on the slope (degrees)
const float FLAT_ANGLE = 4.0;          // tilt below this = level again
const unsigned long CLIMB_MS = 100;    // must stay tilted this long to count as climbing
const unsigned long TOP_MS = 50;      // must stay level this long to count as the top
const float TOP_FORWARD_CM = 2.0;      // drive this far onto the top before spinning
const float SPIN_TARGET_DEG = 305.0;   // a little under 360 because the car coasts
const int SPIN_SPEED = 160;            // spin speed (0-255)

// ramp state machine
// 0 = before ramp, 1 = climbing, 2 = on top, 3 = spin done
int rampState = 0;
unsigned long condStart = 0;
float topDist = 0;
float maxTilt = 0;                     // MAX ANGLE: highest tilt seen this run (degrees)

const int MOTOR_SPEED = 200;

bool running = false;
bool Emer_stop = false;
unsigned long lastLcd = 0;

unsigned long startTime = millis();
const unsigned long sharpTurn = 15;
unsigned long startblackTime = 0;
unsigned long endblackTime = 0;
unsigned long startblackTime1 = 0;
unsigned long endblackTime1 = 0;

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(SENSOR_LEFT, INPUT);
  pinMode(SENSOR_RIGHT, INPUT);
  pinMode(ENCODER_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN), countTick, RISING);
  stopCar();

  lcd.begin(16, 2);

  Wire.begin();                 // must come before mpu.initialize()
  mpu.initialize();
  if (!mpu.testConnection()) {  // warn if the MPU6050 isn't found
    lcd.print("MPU6050 error");
    while (true) { }
  }

  lcd.print("Calibrating...");  // keep the car still and flat
  calibrateMPU();
  lcd.clear();

  lcd.print("Press SELECT");
  lcd.setCursor(0,1);
  lcd.print("Time: 0 s");
}

bool selectPressed() {
  int v = analogRead(A0);
  return (v > 600 && v < 900);
}

void waitRelease() {
  while (selectPressed()) { }   // wait until the button is let go
  delay(50);
}

void rightMotor(int dir) {   // 1 = forward, 0 = stop, -1 = reverse
  if (dir > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  }
  else if (dir < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  }
  else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }
}

void leftMotor(int dir) {  // 1 = forward, 0 = stop, -1 = reverse
  if (dir > 0) {
    digitalWrite(IN4, LOW);
    digitalWrite(IN3, HIGH);
  }
  else if (dir < 0) {
    digitalWrite(IN4, HIGH);
    digitalWrite(IN3, LOW);
  }
  else {
    digitalWrite(IN4, LOW);
    digitalWrite(IN3, LOW);
  }
}

void forward() { 
  leftMotor(1); 
  rightMotor(1); 
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

void turnLeft() { 
  leftMotor(-1);
  rightMotor(1);
  analogWrite(ENA, MOTOR_SPEED *2/3);
  analogWrite(ENB, MOTOR_SPEED*2/3);
}   // right wheel pushes, car turns left

void turnRight(){
  leftMotor(1); 
  rightMotor(-1); 
  analogWrite(ENA, MOTOR_SPEED * 2/3);
  analogWrite(ENB,MOTOR_SPEED *2/3);
}

void reverse(){
  leftMotor(-1); 
  rightMotor(-1); 
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

void turnUntilBlack_right() {

  turnRight();

  // keep turning while on white, stop when black appears again
  while (onWhite_right(SENSOR_RIGHT)) {
    if (!onWhite_left(SENSOR_LEFT)){
      turnLeft();
      delay(71);
      break;
    }
    else if (bothBlack()) {
      if (ignoreBlack()) {                    // on the ramp, keep going
        forward();
        return;
      }
      finishRun();
      return;
    }
    else if (selectPressed()){
      break;
    }
  }
}

void turnUntilBlack_left() {

  turnLeft();

  // keep turning while on white, stop when black appears again
  while (onWhite_left(SENSOR_LEFT)) {
    if (!onWhite_right(SENSOR_RIGHT)){
      turnRight();
      delay(71);
      break;
    }
    else if (bothBlack()) {
      if (ignoreBlack()) {                    // on the ramp, keep going
        forward();
        return;
      }
      finishRun();
      return;
    }
    else if (selectPressed()){
      break;
    }
  }
}

bool onWhite_left(int pin) {
  bool high = digitalRead(pin) == HIGH;
  return LINE_IS_HIGH1 ? high : !high;
}

bool onWhite_right(int pin) {
  bool high = digitalRead(pin) == HIGH;
  return LINE_IS_HIGH2 ? high : !high;
}

bool bothBlack() {
  return !onWhite_left(SENSOR_LEFT) && !onWhite_right(SENSOR_RIGHT);
}

bool ignoreBlack() {
  if (rampState >= 2) return false;                  // on top or after the spin: normal
  return rampState == 1 || readTilt() > RAMP_ANGLE;  // climbing, or just started tilting
}

void finishRun() {
  reverse();                 // short reverse pulse acts as a brake
  delay(30);
  stopCar();
  running = false;           // loop() now ignores the sensors, so crossing onto white won't restart it
  lcd.setCursor(0, 0);       // MAX ANGLE: final ramp angle stays on the top row
  lcd.print("Max: ");
  lcd.print(maxTilt, 1);
  lcd.print((char)223);      // degree symbol on this LCD
  lcd.print("        ");
  lcd.setCursor(0, 1);
  lcd.print("Done Time: ");
  lcd.print((millis() - startTime) / 1000);
  lcd.print(" s  ");
}

void countTick() {
  ticks++;
}

float distanceCm() {
  noInterrupts();
  unsigned long t = ticks;      // copy safely, since the interrupt changes it
  interrupts();
  return (float)t / TICKS_PER_REV * PI * WHEEL_DIAMETER_CM;
}

void stopCar() { 
  leftMotor(0); 
  rightMotor(0); 
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void startRun() {
  if (!Emer_stop) {             // fresh run: distance starts from 0
    noInterrupts();
    ticks = 0;
    interrupts();
    rampState = 0;              // fresh run, ramp not done yet
    condStart = 0;
    maxTilt = 0;                // MAX ANGLE: reset for a fresh run
  }
  Emer_stop = false;
  running = true;
  startTime = millis();
  lcd.clear();
}

// tilt from the accelerometer, in degrees (0 = flat)
float rawTilt() {
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);
  float horiz = sqrt((float)ax * ax + (float)ay * ay);
  return atan2(horiz, (float)az) * 180.0 / PI;
}

// filtered tilt relative to flat ground
float readTilt() {
  tiltF = 0.85 * tiltF + 0.15 * rawTilt();   // smooths out bumps and vibration
  return abs(tiltF - tiltBase);
}

// measure flat-ground tilt and gyro drift (car must be still)
void calibrateMPU() {
  float tiltSum = 0;
  long gzSum = 0;
  for (int i = 0; i < 200; i++) {
    tiltSum += rawTilt();
    gzSum += mpu.getRotationZ();
    delay(5);
  }
  tiltBase = tiltSum / 200;
  tiltF = tiltBase;
  gyroZoffset = gzSum / 200.0;
}

// spin on the spot until the gyro says about 360 degrees
void spin360() {
  stopCar();
  delay(300);                      // let the car settle

  float angle = 0;
  unsigned long last = micros();
  unsigned long t0 = millis();

  leftMotor(-1);                 
  rightMotor(1);
  analogWrite(ENA, SPIN_SPEED);
  analogWrite(ENB, SPIN_SPEED);

  while (abs(angle) < SPIN_TARGET_DEG) {
    unsigned long now = micros();
    float dt = (now - last) / 1000000.0;      // seconds since last reading
    last = now;
    float rate = (mpu.getRotationZ() - gyroZoffset) / 131.0;   // degrees per second
    angle += rate * dt;                       // add up the rotation

    if (millis() - t0 > 6000 || selectPressed()) break;        // safety exit
  }

  stopCar();
  delay(400);

  leftMotor(1);                 
  rightMotor(1);
  analogWrite(ENA, 150);
  analogWrite(ENB, 150);

  delay(1000);

  reverse();
  delay(300);

  stopCar();
  delay(200);
}

// ramp state machine; returns true when it has just done the spin
bool updateRamp() {
  if (rampState == 3) return false;      // already done, so only line following

  float tilt = readTilt();
  if (tilt > maxTilt) maxTilt = tilt;    // MAX ANGLE: remember the steepest reading
  unsigned long now = millis();

  if (rampState == 0) {                  // waiting for the slope
    if (tilt > RAMP_ANGLE) {
      if (condStart == 0) condStart = now;
      if (now - condStart > CLIMB_MS) {
        rampState = 1;
        condStart = 0;
      }
    } else {
      condStart = 0;
    }
  }
  else if (rampState == 1) {             // climbing, waiting for level ground
    if (tilt < FLAT_ANGLE) {
      if (condStart == 0) condStart = now;
      if (now - condStart > TOP_MS) {
        rampState = 2;
        topDist = distanceCm();
        condStart = 0;
      }
    } else {
      condStart = 0;
    }
  }
  else if (rampState == 2) {             // on top: move onto the platform, then spin
    if (distanceCm() - topDist >= TOP_FORWARD_CM) {
      spin360();
      rampState = 3;
      return true;
    }
  }
  return false;
}

void loop() {
  if (!running) {
    if (selectPressed()) {
      waitRelease();
      startRun();
    }
    return;
  }

  // SELECT while running = emergency stop (distance is kept)
  if (selectPressed()) {
    waitRelease();
    stopCar();
    Emer_stop = true;
    running = false;
    lcd.setCursor(0, 1);
    lcd.print("Emergency Stop  ");
    return;
  }

  if (updateRamp()) return;     // ramp check; after the spin, start the next pass fresh

  // MAX ANGLE: show the steepest angle so far, every 200 ms
  if (millis() - lastLcd >= 200) {
    lastLcd = millis();
    lcd.setCursor(0, 0);
    lcd.print("Max: ");
    lcd.print(maxTilt, 1);
    lcd.print((char)223);       // degree symbol on this LCD
    lcd.print("        ");
  }

  unsigned long elapsedMs = millis() - startTime;
  unsigned long elapsed = elapsedMs / 1000;

  lcd.setCursor(0, 1);
  lcd.print("Time: ");
  lcd.print(elapsed);
  lcd.print(" s   ");

  // before the ramp, ignore the line and just drive straight
  if (rampState < 2) {
    forward();
    return;
  }

  bool left  = onWhite_left(SENSOR_LEFT);
  bool right = onWhite_right(SENSOR_RIGHT);

  if (left && !right) {
    startblackTime = millis();
    endblackTime = startblackTime;              // no stale value
    turnRight();
    while (!onWhite_right(SENSOR_RIGHT)){
      endblackTime = millis();
      if (!onWhite_left(SENSOR_LEFT)) {         // both on black
        if (ignoreBlack()) {                    // on the ramp, keep going
          forward();
          return;
        }
        finishRun();
        return;
      }
      if (selectPressed()) break;               // exit
    }
    if (endblackTime - startblackTime > sharpTurn){
      turnUntilBlack_right();
      if (bothBlack() && !ignoreBlack()) {
        finishRun();
        return;
      }
    }
  }
  else if (!left && right) {
    startblackTime = millis();
    endblackTime = startblackTime;              // no stale value
    turnLeft();
    while (!onWhite_left(SENSOR_LEFT)){
      endblackTime = millis();
      if (!onWhite_right(SENSOR_RIGHT)) {       // both on black
        if (ignoreBlack()) {                    // on the ramp, keep going
          forward();
          return;
        }
        finishRun();
        return;
      }
      if (selectPressed()) break;               // exit
    }
    delay(35);
    if (endblackTime - startblackTime > sharpTurn){
      turnUntilBlack_left();
      if (bothBlack() && !ignoreBlack()) {
        finishRun();
        return;
      }
      turnRight();
    }
  } 
  else if (left && right) {
    forward();
  } 
  else {                                        // both on black
    if (ignoreBlack()) {
      forward();                                // on the ramp, drive on
    } else {
      finishRun();                              // flat ground: stop for good
    }
  }
}
