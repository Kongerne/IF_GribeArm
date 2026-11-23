#include "IF_GribeArm.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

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
constexpr int32_t  nul_offset_M = 0;//motor position ved 0grader ved skraldespanden
constexpr int32_t  max_offset_M = 140;//motor position ved 140grader

constexpr int32_t  open_K = 90;//encoder position hvor kloen er åben

//Encoder setup
//Tæller positionen af encoderen, volatile fordi ISR ændre dem.
static volatile int32_t posK = 0; //EN_H_A_K, EN_H_B_K
static volatile int32_t posM = 0; //EN_H_A_M, EN_H_B_M

static uint8_t lastK, lastM;

//bruges til at tælle op og ned
static const int8_t qTable[16] = {
    0, +1, -1, 0,
    -1, 0, 0, +1,
    +1, 0, 0, -1,
    0, -1, +1, 0
};


ISR(PCINT0_vect)
{
    uint8_t pa = PINA; //kigger på hele port A

    //flytter PA1 & PA2 ned til bit 0 & 1, beholder 2 sidste bit
    uint8_t k = (((pa >> EN_H_B_K) & 1) << 1) | ((pa >> EN_H_A_K) & 1);
    //gør det samme som over for PA3 & PA4
    uint8_t m = (((pa >> EN_W_B_M) & 1) << 1) | ((pa >> EN_W_A_M) & 1);

    //kigger i qTable om der er noget der har bevæget sig og i hvilken vej
    posK += qTable[(lastK << 2) | k]; 
    posM+= qTable[(lastm << 2) | m];

    //Gammer sidste "k/m"
    lastK = k;
    lastM = m;
}

//Constructor
IF_GribeArm::IF_GribeArm(){
    //Retning pins som output
    DDRB |= (1 << AIN2_K) | (1 << AIN1_K);
    DDRE |= (1 << BIN1_M) | (1 << STBY_arm);
    DDRA |= (1 << BIN2_M);

    //PWM pins output
    DDRB |= (1 << PWMA_K) | (1 << PWMB_M);

    //Encider-pins som input
    DDRA &= ~((1 << EN_H_A_K) | (1 << EN_H_B_K) | (1 << EN_W_A_M) | (1 << EN_W_B_M));

    //Timer 3: fast PWM 8-bit, non inverting , prescaler 8
    TCCR3A = (1 << COM3A1) | (1 << COM3B1) | (1 << WGM30);
    TCCR3B = (1 << WGM32) | (1 << CS31);
    OCR3A = 0;   // motorer stoppet
    OCR3B = 0;

    //Encoder, læser start tilstand inden interrupt startes
    uint8_t pa = PINA; //kigger på hele port A
    //flytter PA1 & PA2 ned til bit 0 & 1, beholder 2 sidste bit
    uint8_t lastK = (((pa >> EN_H_B_K) & 1) << 1) | ((pa >> EN_H_A_K) & 1);
    //gør det samme som over for PA3 & PA4
    uint8_t lastM = (((pa >> EN_W_B_M) & 1) << 1) | ((pa >> EN_W_A_M) & 1);

    //slår change interrupt til på PA1-4
    PCMSK0 |= (1 << PCINT1) | (1 << PCINT2) | (1 << PCINT3) | (1 << PCINT4);
    //aktivere change interrupt for denne gruppe af pins
    PCICR |= (1 << PCIE0);

    sei();

    // sætter STBY høj
    PORTE |= (1 << STBY_arm);
}

//hjælpe funktioner

void IF_GribeArm::setMotorK(int16_t speed){
    PORTE |= (1 << STBY_arm);

    if (speed > 0){ //positiv bevægelse
        PORTB |= (1 << AIN1_K); //sætter AIN1 til 1
        PORTB &= ~(1 << AIN2_K); //sætter AIN2 til 0
    }
    else if (speed < 0){ //negativ bevægelse
        PORTB &= ~(1 << AIN1_K);
        PORTB |= (1 << AIN2_K);
        speed = -speed;
    }
    else { //sætte de to indput til 0
        PORTB &= ~(1 << AIN1_K);
        PORTB &= ~(1 << AIN2_K);
    }

    if (speed > 255) speed = 255; // sætter max til 255 for både negative & positiv

    OCR3B = speed; // sætter hastigheden
}

void IF_GribeArm::setMotorM(int16_t speed){
    PORTE |= (1 << STBY_arm);

    if (speed > 0){ //positiv bevægelse
        PORTE |= (1 << BIN1_M); //sætter BIN2 til 1
        PORTA &= ~(1 << BIN2_M); //sætter BIN2 til 0
    }
    else if (speed < 0){ //negativ bevægelse
        PORTE &= ~(1 << BIN1_M);
        PORTA |= (1 << BIN2_M);
        speed = -speed;
    }
    else { //sætte de to indput til 0
        PORTE &= ~(1 << BIN1_M);
        PORTA &= ~(1 << BIN2_M);
    }

    if (speed > 255) speed = 255; // sætter max til 255 for både negative & positiv

    OCR3B = speed; // sætter hastigheden
}

int32_t IF_GribeArm::getPosM(){
    int32_t p;
    //sørger for at der ikke bliver kaldt et interrupt mens position bliver læst da den består af 4 bytes, derfor bruges atomic.
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {p = posM;} 
    return p;
}

int32_t IF_GribeArm::getPosK(){
    int32_t p;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {p = posM;}
    return p;
}

bool IF_GribeArm::moveToM(int32_t target){
    constexpr int16_t speed = 80;
    constexpr uint16_t timeoutMs = 3000;
    
    int32_t err = target - getPosM();
    if (err == 0) return true; //er allerde der
    
    int8_t dir = (err > 0) ? 1 : -1; //retning om moteren kør forlæns eller baglæns

    setMotorM(dir * speed); //sætter hastighed på motoren den rigtige vej

    for (uint16_t t = 0, t < timeoutMs; t++)
    {
        err = target - getPosM();
        if ((dir > 0 && err <= 0) || (dir < 0 && err >= 0)){
            setMotorM(0); //nået target
            return true
        }
        delay(1);
    }

    setMotorM(0);
    return false; //timeout

}

bool IF_GribeArm::moveToK(int32_t target){
    constexpr int16_t speed = 80;
    constexpr uint16_t timeoutMs = 3000;
    
    int32_t err = target - getPosK();
    if (err == 0) return true; //er allerde der
    
    int8_t dir = (err > 0) ? 1 : -1; //retning om moteren kør forlæns eller baglæns

    setMotorK(dir * speed); //sætter hastighed på motoren den rigtige vej

    for (uint16_t t = 0, t < timeoutMs; t++)
    {
        err = target - getPosK();
        if ((dir > 0 && err <= 0) || (dir < 0 && err >= 0)){
            setMotorK(0); //nået target
            return true
        }
        delay(1);
    }

    setMotorK(0);
    return false; //timeout
}


// funktioner der bliver kaldt i main

void IF_GribeArm::home(){

}

void IF_GribeArm::gripContainer(){
/*check om arm er ved 0
    hvis ik kør arm til 0 (putdowncontainer)

luk hånd indtil knap er høj    */

}

void IF_GribeArm::liftContainer() {moveToM(max_offset_M);}

void IF_GribeArm::putDownContainer() {moveToM(nul_offset_M);}

void IF_GribeArm::shakeContainer(){
/*loop 5 gange, 
    nuværende position +- 5 grader*/
}

void IF_GribeArm::releaseContainer(){moveToK(open_K);}

