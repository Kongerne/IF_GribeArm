#include "IF_GribeArm.h"
#include <avr/io.h>

//driver enable
constexpr uint8_t  STBY_arm = PE6;

//Konfigurering af pins til klo
constexpr uint8_t  EN_H_A_K = PA1;
constexpr uint8_t  EN_H_B_K = PA2;
constexpr uint8_t  AIN1_K = PB5;
constexpr uint8_t  AIN2_K = PB0;
constexpr uint8_t  PWMA_K = PB6;

//Konfigurering af pins til motor
constexpr uint8_t  EN_W_A_M = PA3;
constexpr uint8_t  EN_W_B_M = PA4;
constexpr uint8_t  BIN1_M = PE5;
constexpr uint8_t  BIN2_M = PA0;
constexpr uint8_t  PWMB_M = PB7;

//kalibering
int32_t  nul_offset_M = 0;//motor position ved 0grader ved skraldespanden
int32_t  max_offset_M = 140;//motor position ved 140grader

int32_t  open_K = 90;//encoder position hvor kloen er åben


IF_GribeArm::IF_GribeArm(){

}

void IF_GribeArm::gripContainer(){
/*check om arm er ved 0
    hvis ik kør arm til 0 (putdowncontainer)

luk hånd indtil knap er høj    */

}

void IF_GribeArm::liftContainer(){
/*check posion af enconder motor
    hvis i 140* gør ingen ting
ellers 
    gå til 140**/


}

void IF_GribeArm::shakeContainer(){
/*loop 5 gange, 
    nuværende position +- 5 grader*/
}

void IF_GribeArm::putDownContainer(){
/*check posion af enconder motor
    hvis i 0* gør ingen ting
ellers 
    gå til 0**/
}

void IF_GribeArm::releaseContainer(){
/*check om arm er ved 0
    hvis ik kør arm til 0 (putdowncontainer)

åben arm til open_K */
}

