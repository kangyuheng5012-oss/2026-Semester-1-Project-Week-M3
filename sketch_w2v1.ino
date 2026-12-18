#include <LiquidCrystal.h>

// LCD keypad shield pins
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);  // RS, E, D4, D5, D6, D7

// L298N motor driver pins (chosen to avoid the pins the shield uses)
const int ENA = 3;
const int IN1 = 1;    // Right motor direction
const int IN2 = A3;
const int ENB = 11;
const int IN3 = A4;   // Left motor direction
const int IN4 = 2;

const int SENSOR_LEFT  = 12;
const int SENSOR_RIGHT = 13;
const bool LINE_IS_HIGH = true;

const int MOTOR_SPEED = 80;
const unsigned long RUN_TIME = 10;    // seconds

unsigned long startTime;
unsigned long savedMs = 0;   // time already counted before an emergency stop
bool running = false;
bool Emer_stop = false;

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  stopCar();

  lcd.begin(16, 2);
  lcd.print("Press SELECT");
}

bool selectPressed() {
  int v = analogRead(A0);
  return (v > 600 && v < 900);
}

void waitRelease() {
  while (selectPressed()) { }   // wait until the button is let go
  delay(50);
}

void driveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

void stopCar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void leftMotor(int dir) {   // 1 = forward, 0 = stop
  if (dir != 0) {
    digitalWrite(IN1, HIGH);
  }
else {
   digitalWrite(IN1, LOW);
}
digitalWrite(IN2, LOW);
}

void rightMotor(int dir) {
  if (dir != 0) {
    digitalWrite(IN4, HIGH);
  }
else {
   digitalWrite(IN4, LOW);
}
digitalWrite(IN3, LOW);
}

void forward() { 
  leftMotor(1); 
  rightMotor(1); 
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
  }

void turnLeft() { 
  leftMotor(0);
  rightMotor(1);
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, 0);
   }   // right wheel pushes, car turns left

void turnRight(){
   leftMotor(1); 
   rightMotor(0); 
   analogWrite(ENA, 0);
  analogWrite(ENB, MOTOR_SPEED);
   }
void stopCar() { 
  leftMotor(0); 
  rightMotor(0); 
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  }

bool onLine(int pin) {
  bool high = digitalRead(pin) == HIGH;
  return LINE_IS_HIGH ? high : !high;
}

void startRun() {
  if (!Emer_stop) savedMs = 0;      // fresh run starts from 0
  Emer_stop = false;
  startTime = millis() - savedMs;   // resume from where it stopped
  running = true;
  lcd.clear();
  lcd.print("Moving...");
  driveForward();
}

void loop() {
  if (!running) {
    if (selectPressed()) {
      waitRelease();
      startRun();               // fresh start, or resume after emergency stop
    }
    return;
  }

  // SELECT while running = emergency stop
  if (selectPressed()) {
    waitRelease();
    stopCar();
    savedMs = elapsedMs;        // remember how far we got
    Emer_stop = true;
    running = false;
    lcd.setCursor(0, 0);
    lcd.print("Emergency Stop  ");
    return;
  }

bool left  = onLine(SENSOR_LEFT);
  bool right = onLine(SENSOR_RIGHT);

  lcd.setCursor(0, 1);
  if (!left && !right) {          // line is between the sensors
    forward();
    lcd.print("Forward   ");
  } else if (left && !right) {    // line drifted to the left
    turnLeft();
    lcd.print("Turn left ");
  } else if (!left && right) {    // line drifted to the right
    turnRight();
    lcd.print("Turn right");
  } else {                        // both on black: crossing or end of track
    stopCar();
    lcd.print("Stop      ");
  }
  
}