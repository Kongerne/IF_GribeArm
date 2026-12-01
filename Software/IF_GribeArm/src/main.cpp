#include <Arduino.h>
#include "IF_GribeArm.h"
#include "IF_arduino.h"


IF_arduino pi;
IF_GribeArm* arm = nullptr;

void setup() {
  // Slå clockdeling fra. De to CLKPR-linjer skal stå lige efter hinanden
  noInterrupts();
  CLKPR = _BV(CLKPCE);
  CLKPR = 0;
  interrupts();

  pi.begin();   // 9600
  
  Serial.begin(9600);
  arm = new IF_GribeArm();      // constructoren kører her
  //arm->setMotorM(100);          // kør armen forlæns
  //arm->setMotorK(-200); 
  

}

void loop() {
  arm->setMotorK(-200); 
  //pi.sendLog("hej anton\n");
  _delay_ms(4000);
  arm->setMotorK(200); 
  _delay_ms(4000);
}
