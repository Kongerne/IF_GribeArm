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
  
  /*if(arm->home_K()){
    pi.sendLog("\nKlo homed successfully.");
    char buffer[12];
    itoa(arm->getPosK(), buffer, 10);
    pi.sendLog(buffer);
  }*/

  /*if(arm->home_M()){
    pi.sendLog("\narm homed successfully.");
    char buffer[12];
    itoa(arm->getPosM(), buffer, 10);
    pi.sendLog(buffer);
  }*/

  //arm->home_K();
  //arm->home_M();
  arm->moveToM(240, 80);

  /*arm->putDownContainer();
   char buffer[12];
    itoa(arm->getPosM(), buffer, 10);
    pi.sendLog(buffer);
  arm->gripContainer();
    itoa(arm->getPosK(), buffer, 10);
    pi.sendLog(buffer);

  arm->liftContainer();
  arm->shakeContainer();*/


}

void loop() {
    char buffer[12];
    itoa(arm->getPosM(), buffer, 10);
    pi.sendLog(buffer);
    pi.sendLog("\n");
    delay(200);
}
