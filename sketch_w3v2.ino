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

float accAngleX, accAngleY;
float gyroAngleX, gyroAngleY, gyroAngleZ;
float roll, pitch;

const int MOTOR_SPEED = 255;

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

  mpu.initialize();

  Wire.begin();

  lcd.begin(16, 2);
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
  leftMotor(1);
  rightMotor(-1);
  analogWrite(ENA, MOTOR_SPEED *2/3);
  analogWrite(ENB, MOTOR_SPEED*2/3);
   }   // right wheel pushes, car turns left

void turnRight(){
  leftMotor(-1); 
   rightMotor(1); 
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

  // 2) keep turning while on white, stop when black appears again
  while (onWhite_right(SENSOR_RIGHT)) {
    if (!onWhite_left(SENSOR_LEFT)){
      turnLeft();
      delay(71);
      break;
    }
    else if (!onWhite_left(SENSOR_LEFT) && !onWhite_right(SENSOR_RIGHT)){
      break;
    }
    else if (selectPressed()){
      break;
    }
  }
}

void turnUntilBlack_left() {

  turnLeft();

  // 2) keep turning while on white, stop when black appears again
  while (onWhite_right(SENSOR_LEFT)) {
    if (!onWhite_left(SENSOR_RIGHT)){
      turnRight();
      delay(71);
      break;
    }
    else if (!onWhite_left(SENSOR_LEFT) && !onWhite_right(SENSOR_RIGHT)){
      break;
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

void finishRun() {
  reverse();                 // short reverse pulse acts as a brake
  delay(30);
  stopCar();
  running = false;           // loop() now ignores the sensors, so crossing onto white won't restart it
  lcd.setCursor(0, 0);
  lcd.print("Dist: ");
  lcd.print(distanceCm(), 1);
  lcd.print(" cm   ");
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
  }
  Emer_stop = false;
  running = true;
  startTime = millis();
  lcd.clear();
}

float mpu_loop() 
{
int16_t AccX, AccY, AccZ;
int16_t gyroX, gyroY, gyroZ;


 mpu.getMotion6(&AccX, &AccY, &AccZ, &gyroX, &gyroY, &gyroZ);

  accAngleX = atan(AccY / sqrt(pow(AccX, 2) + pow(AccZ, 2))) * 180 / PI;
  accAngleY = atan(-1 * AccX / sqrt(pow(AccY, 2) + pow(AccZ, 2))) * 180 / PI;

  gyroAngleX = gyroX / 131;
  gyroAngleY = gyroY / 131;
  gyroAngleZ = gyroZ / 131;

  roll = 0.96 * (gyroAngleX + gyroX * 0.005) + 0.04 * accAngleX;
  pitch = 0.96 * (gyroAngleY + gyroY * 0.005) + 0.04 * accAngleY;


return pitch;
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

  // Show distance every 100 ms
  if (millis() - lastLcd >= 200) {
    lastLcd = millis();
    lcd.setCursor(0, 0);
    lcd.print("Dist: ");
    lcd.print(distanceCm(), 1);
    lcd.print(" cm   ");
  }

  bool left  = onWhite_left(SENSOR_LEFT);
  bool right = onWhite_right(SENSOR_RIGHT);

 unsigned long elapsedMs = millis() - startTime;
  unsigned long elapsed = elapsedMs / 1000;

  lcd.setCursor(0, 1);
  lcd.print("Time: ");
  lcd.print(elapsed);
  lcd.print(" s   ");

  if (left && !right) {
    startblackTime = millis();
    endblackTime = startblackTime;              // FIXED: no stale value
    turnRight();
    while (!onWhite_right(SENSOR_RIGHT)){
      endblackTime = millis();
      if (!onWhite_left(SENSOR_LEFT)) {          // ADDED: both on black
        finishRun();
        return;
      }
      if (selectPressed()) break;   // FIXED: exit
    }
    if (endblackTime - startblackTime > sharpTurn){
      turnUntilBlack_right();
      if (bothBlack()) {                        // ADDED
        finishRun();
        return;
      }
    }
  }
  else if (!left && right) {
    startblackTime = millis();
    endblackTime = startblackTime;              // FIXED: no stale value
    turnLeft();
    while (!onWhite_left(SENSOR_LEFT)){
      endblackTime = millis();                  // FIXED: removed the break
      if (!onWhite_right(SENSOR_RIGHT)) {        // ADDED: both on black
        finishRun();
        return;
      }
      if (selectPressed()) break;   // FIXED: exit
    }
    delay(35);
    if (endblackTime - startblackTime > sharpTurn){
      turnUntilBlack_left();
      if (bothBlack()) {                        // ADDED
        finishRun();
        return;
      }
      turnRight();
    }
  } 
  else if (left && right) {
    forward();
  } 
  else {                                        // CHANGED: both on black = stop for good
    finishRun();
  }
}