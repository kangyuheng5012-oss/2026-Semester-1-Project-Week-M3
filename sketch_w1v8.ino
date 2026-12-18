#include <LiquidCrystal.h>

// LCD keypad shield pins
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);  // RS, E, D4, D5, D6, D7

// L298N motor driver pins (chosen to avoid the pins the shield uses)
const int ENA = 3
const int IN1 = 1;    // Right motor direction
const int IN2 = A3;
const int ENB = 11
const int IN3 = A4;   // Left motor direction
const int IN4 = 2;

const int MOTOR_SPEED = 100;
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
  lcd.setCursor(0, 1);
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

  unsigned long elapsedMs = millis() - startTime;
  unsigned long elapsed = elapsedMs / 1000;

  lcd.setCursor(0, 1);
  lcd.print("Time: ");
  lcd.print(elapsed);
  lcd.print(" s   ");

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

  // Normal finish
  if (elapsed >= RUN_TIME) {
    stopCar();
    running = false;
    Emer_stop = false;          // next press starts from 0
    lcd.setCursor(0, 0);
    lcd.print("Stopped!        ");
  }
}