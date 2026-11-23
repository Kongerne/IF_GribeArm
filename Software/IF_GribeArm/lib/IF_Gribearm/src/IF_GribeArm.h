#include <Arduino.h>
#include <stdint.h>

#pragma once

class IF_GribeArm
{
public:
    IF_GribeArm();

    void home();                   //kaldes i setup når bilen startes
    void gripContainer();       
    void liftContainer();
    void shakeContainer();         //ruster containeren 5 gange
    void putDownContainer();
    void releaseContainer();

private: 
    void setMotorM(int16_t speed); // -255..255, arm
    void setMotorK(int16_t speed); // -255..255, klo
    int32_t getPosM();             // læsning af encoder på motor
    int32_t getPosK();             // læsning af encoder på kloen
    bool moveToM(int32_t target);  // bevæger armen til target grader
    bool moveToK(int32_t target);  // bevæger kloen til target grader


};