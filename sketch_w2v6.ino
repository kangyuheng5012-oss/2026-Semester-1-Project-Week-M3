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

// IR sensors
const int SENSOR_LEFT  = 13;
const int SENSOR_RIGHT = 12;
const bool LINE_IS_HIGHleft = true;   // set to false if the car steers away from the line
const bool LINE_IS_HIGHright = false;

// Encoder
const int ENCODER_PIN = 2;               // must be pin 2 or 3 (interrupt pins)
const int TICKS_PER_REV = 388;
const float WHEEL_DIAMETER_CM = 6.5;     // MEASURE YOUR WHEEL and change this
volatile unsigned long ticks = 0;

const int MOTOR_SPEED = 150;

bool running = false;
bool Emer_stop = false;
unsigned long lastLcd = 0;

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

void leftMotor(int dir) {   // 1 = forward, 0 = stop, -1 = reverse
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

void rightMotor(int dir) {  // 1 = forward, 0 = stop, -1 = reverse
  if (dir > 0) {
    digitalWrite(IN4, HIGH);
    digitalWrite(IN3, LOW);
  }
  else if (dir < 0) {
    digitalWrite(IN4, LOW);
    digitalWrite(IN3, HIGH);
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
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, 200);
   }   // right wheel pushes, car turns left

void turnRight(){
  leftMotor(-1); 
   rightMotor(-1); 
   analogWrite(ENA, 200);
  analogWrite(ENB, 200);
  delay(10);
   leftMotor(-1); 
   rightMotor(1); 
   analogWrite(ENA, 200);
  analogWrite(ENB, 200);
   }

void stopCar() { 
  leftMotor(0); 
  rightMotor(0); 
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  }

  void turnUntilBlack() {
  unsigned long t0 = millis();          // safety timer
  
//keep turning while on white, and stop when black appears again
while (!onLineleft(SENSOR_LEFT) && !onLineright(SENSOR_RIGHT)) {
  rightMotor(1);
  leftMotor(-1);            
  analogWrite(ENA, 200);         
  analogWrite(ENB, MOTOR_SPEED);// start spinning
  if (onLineleft(SENSOR_LEFT)) {
    break;
  }
  else if (millis() - t0 >3000 || selectPressed())
  break;
}
  stopCar();
}

bool onLineleft(int pin) {
  bool high = digitalRead(pin) == HIGH;
  return LINE_IS_HIGHleft ? high : !high;
}

bool onLineright(int pin){
  bool high = digitalRead(pin) == HIGH;
  return LINE_IS_HIGHright ? high : !high;
}

void countTick() {
  ticks++;
}

float distanceCm() {
  noInterrupts();
  unsigned long t = ticks;      // copy safely, since the interrupt changes it
  interrupts();
  return (float)(t / TICKS_PER_REV) * PI * WHEEL_DIAMETER_CM;
}

void startRun() {
  if (!Emer_stop) {             // fresh run: distance starts from 0
    noInterrupts();
    ticks = 0;
    interrupts();
  }
  Emer_stop = false;
  running = true;
  lcd.clear();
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

  // Show distance every 200 ms
  if (millis() - lastLcd >= 200) {
    lastLcd = millis();
    lcd.setCursor(0, 0);
    lcd.print("Dist: ");
    lcd.print(distanceCm(), 1);
    lcd.print(" cm   ");
  }

  bool left  = onLineleft(SENSOR_LEFT);
  bool right = onLineright(SENSOR_RIGHT);

  lcd.setCursor(0, 1);
  if (left && right) {
    forward();
    lcd.print("Forward         ");
  } else if (left && !right) {
      turnUntilBlack();
    lcd.print("Turn right       ");
  } else if (!left && right) {
    turnLeft();
    lcd.print("Turn left     ");
  } else {
    stopCar();
    lcd.print("Stop            ");
  }
}