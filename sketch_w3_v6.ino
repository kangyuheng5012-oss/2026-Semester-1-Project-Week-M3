#include <LiquidCrystal.h>

// LCD keypad shield pins
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

#define led1 13
#define in1 A1
#define in2 A3
#define in3 A4
#define in4 A2
#define ENA 3
#define ENB 11

void setup() {
  Serial.begin(9600);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  pinMode(led1, OUTPUT);

  lcd.begin(16, 2);
  lcd.print("Start");
  lcd.setCursor(0,1);
}

void loop() {
  if (Serial.available() > 0) {
    char inputvalue = Serial.read();

    switch (inputvalue) {
      case 'F': // Forward
        digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
        digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
        analogWrite(ENA,200);
        analogWrite(ENB,200);
        break;
      case 'B': // Backward
        digitalWrite(in1, LOW); digitalWrite(in2, HIGH);
        digitalWrite(in3, LOW); digitalWrite(in4, HIGH);
        analogWrite(ENA,200);
        analogWrite(ENB,200); 
        break;
      case 'R': // Right
        digitalWrite(in1, LOW); digitalWrite(in2, HIGH);
        digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
        analogWrite(ENA,200);
        analogWrite(ENB,200); 
        break;
      case 'L': // Left
        digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
        digitalWrite(in3, LOW); digitalWrite(in4, HIGH);
        analogWrite(ENA,200);
        analogWrite(ENB,200); 
        break;
      case 'G': // Forward left
        digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
        digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
        analogWrite(ENA,150);
        analogWrite(ENB,200);
        break;
      case 'H': // Forward right
        digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
        digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
        analogWrite(ENA,200);
        analogWrite(ENB,150);
        break;
      case 'I': // Backwards left
        digitalWrite(in1, LOW); digitalWrite(in2, HIGH);
        digitalWrite(in3, LOW); digitalWrite(in4, HIGH);
        analogWrite(ENA,200);
        analogWrite(ENB,150);
        break;
      case 'J': // Backwards right
        digitalWrite(in1, LOW); digitalWrite(in2, HIGH);
        digitalWrite(in3, LOW); digitalWrite(in4, HIGH);
        analogWrite(ENA,150);
        analogWrite(ENB,200);
        break;
      case 'S': // Stop
        digitalWrite(in1, LOW); digitalWrite(in2, LOW);
        digitalWrite(in3, LOW); digitalWrite(in4, LOW);
        analogWrite(ENA,0);
        analogWrite(ENB,0);
        break;
    }
  }
}