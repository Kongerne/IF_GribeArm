#include <Arduino.h>
#include "IF_GribeArm.h"

IF_GribeArm* arm = nullptr;

void setup() {
  Serial.begin(115200);
  arm = new IF_GribeArm();      // constructoren kører her
  arm->setMotorM(100);          // kør armen forlæns
  arm->setMotorK(-100); 
}

void loop() {
  Serial.println(arm->getPosM());   // kræver at getPosM er public
  delay(200);
}


/*void setup() {
  Serial.begin(115200);

  // Driver og retning (BIN1 høj, BIN2 lav)
  DDRE |= (1 << PE6);  PORTE |= (1 << PE6);
  DDRB |= (1 << PB0) | (1 << PB5) | (1 << PB7);
  PORTB |=  (1 << PB0);
  PORTB &= ~(1 << PB5);

  // Hvad har Arduino-core sat op? (bruges til at se, om Timer4/strømsparing er involveret)
  Serial.print(F("PRR1=0b"));    Serial.println(PRR1, BIN);
  Serial.print(F("TCCR4A=0b"));  Serial.println(TCCR4A, BIN);
  Serial.print(F("TCCR4B=0b"));  Serial.println(TCCR4B, BIN);

  // Slå Timer3 til og Timer4 fra, så modulatoren ikke kan aktiveres
  PRR1 &= ~(1 << PRTIM3);
  TCCR4A = 0;
  TCCR4B = 0;

  TCCR3A = (1 << COM3B1) | (1 << WGM30);
  TCCR3B = (1 << WGM32) | (1 << CS31);
  OCR3B  = 255;

  Serial.println(F("Trin 1: PD2 input med pull-up, PORTB7 = 0"));
  PORTD |= (1 << PD2);
  delay(3000);

  Serial.println(F("Trin 2: PORTB7 = 1"));
  PORTB |= (1 << PB7);
  delay(3000);

  Serial.println(F("Trin 3: PD2 som output, høj"));
  DDRD |= (1 << PD2);
  PORTD |= (1 << PD2);
}

void loop() {}*/