#include <LiquidCrystal.h>

// LCD keypad shield pins
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);  // RS, E, D4, D5, D6, D7

// L298N motor driver pins (chosen to avoid the pins the shield uses)
const int ENA = 3;
const int IN1 = A1;    // Right motor direction
const int IN2 = A3;
const int ENB = 11;
const int IN3 = A4;   // Left motor direction
const int IN4 = A2;

const int trigPin = 2;
const int echoPin = 12;

float duration;
float distance;

char command;

const int MOTOR_SPEED = 180;

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  Serial.begin(9600);

  lcd.begin(16, 2);
  lcd.setCursor(0,1);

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
void stopCar() { 
  leftMotor(0); 
  rightMotor(0); 
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void obj_det()
{
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    distance = 999;  // No echo detected
  }
  else {
    distance = duration * 0.0343 / 2;
  }


}



void loop() {

  // Continuously check ultrasonic sensor
  obj_det();

  // Update command only when new data arrives
  if (Serial.available() > 0) {
    command = Serial.read();
  }

  // Obstacle detection has highest priority
  if (distance < 50) {

    stopCar();

    lcd.setCursor(0, 0);
    lcd.print("OBSTACLE DETECTED");

    lcd.setCursor(0, 1);
    lcd.print("CAR STOPPED     ");

  }

  else {

    if (command == 'F') {
      forward();
    }

    else if (command == 'B') {
      reverse();
    }

    else if (command == 'L') {
      turnLeft();
    }

    else if (command == 'R') {
      turnRight();
    }

    else if (command == 'S') {
      stopCar();
    }

    lcd.setCursor(0, 0);
    lcd.print("Distance: ");
    lcd.print(distance);
    lcd.print(" cm   ");

    lcd.setCursor(0, 1);
    lcd.print("Command: ");
    lcd.print(command);
    lcd.print("       ");
  }

  delay(50);
}
