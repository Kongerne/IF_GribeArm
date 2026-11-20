#include <Arduino.h>


#pragma once

struct IF_GribeArm
{
    IF_GribeArm();

    void gripContainer();

    void liftContainer();

    void shakeContainer();

    void putDownContainer();

    void releaseContainer();
};