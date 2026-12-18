#include <LiquidCrystal.h>

// LCD keypad shield pins
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);  // RS, E, D4, D5, D6, D7

// L298N motor driver pins (chosen to avoid the pins the shield uses)
const int IN1 = A2;    // Right motor direction
const int IN2 = A3;
const int IN3 = A4;   // Left motor direction
const int IN4 = A1;

const unsigned long RUN_TIME = 10;    // seconds

unsigned long startTime;
bool running = true;

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  lcd.begin(16, 2);
  startRun();   // timer starts at 0 and the car begins moving
}

void startRun() {
  startTime = millis();
  running = true;
  driveForward();
  lcd.clear();
  lcd.print("Moving...");
}

void driveForward() {
  digitalWrite(IN1, HIGH); //prb analogwrite for the changed pins
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopCar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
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
