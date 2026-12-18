#include <LiquidCrystal.h>

// LCD keypad shield pins
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);  // RS, E, D4, D5, D6, D7

// L298N motor driver pins (chosen to avoid the pins the shield uses)
const int ENA = 3;    // Left motor speed (PWM)
const int IN1 = 2;    // Left motor direction
const int IN2 = A3;
const int ENB = A2;   // Right motor speed (PWM)
const int IN3 = A4;   // Right motor direction
const int IN4 = A1;

const int MOTOR_SPEED = 100;          // 0-255, adjust so the car drives straight
const unsigned long RUN_TIME = 10;    // seconds

unsigned long startTime;
bool running = true;

void driveForward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

void stopCar() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void startRun() {
  startTime = millis();
  running = true;
  driveForward();
  lcd.clear();
  lcd.print("Moving...");
}

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  lcd.begin(16, 2);
  startRun();   // timer starts at 0 and the car begins moving
}


void loop() {
  if (running) {
    unsigned long elapsed = (millis() - startTime) / 1000;

    lcd.setCursor(0, 1);
    lcd.print("Time: ");
    lcd.print(elapsed);
    lcd.print(" s   ");

    if (elapsed >= RUN_TIME) {
      stopCar();
      running = false;
      lcd.setCursor(0, 0);
      lcd.print("Stopped!        ");
    }
  }
  }
