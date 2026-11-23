#include "IF_GribeArm.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

//**********Variabler***********/
//bruger variabler
constexpr int16_t std_speed = 80;//standard hastighed for armen og klo
constexpr int16_t std_speed_slow = std_speed * 0.8; //80% af std_speed

//kalibering
constexpr int32_t  nul_offset_M = 0;//motor position ved 0grader ved skraldespanden
constexpr int32_t  max_offset_M = 140;//motor position ved 140grader

constexpr int32_t  open_K = 90;//encoder position hvor kloen er åben


//**********PIN confirgurtion***********/
//driver enable pin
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

//limitswitch
constexpr uint8_t home_lim = PC7; 
constexpr uint8_t knp_klo = PE4; 

//**********ENCODER***********/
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

//Interrupt
ISR(PCINT0_vect)
{
    uint8_t pa = PINA; //kigger på hele port A

    //flytter PA1 & PA2 ned til bit 0 & 1, beholder 2 sidste bit
    uint8_t k = (((pa >> EN_H_B_K) & 1) << 1) | ((pa >> EN_H_A_K) & 1);
    //gør det samme som over for PA3 & PA4
    uint8_t m = (((pa >> EN_W_B_M) & 1) << 1) | ((pa >> EN_W_A_M) & 1);

    //kigger i qTable om der er noget der har bevæget sig og i hvilken vej
    posK += qTable[(lastK << 2) | k]; 
    posM+= qTable[(lastM << 2) | m];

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

    //Limit switch som input, samt aktivere den interne pull-up modstand
    DDRC &= ~(1 << home_lim);
    PORTC |= (1 << home_lim);

    DDRE &= ~(1 << knp_klo);
    PORTE |= (1 << knp_klo);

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
    lastK = (((pa >> EN_H_B_K) & 1) << 1) | ((pa >> EN_H_A_K) & 1);
    //gør det samme som over for PA3 & PA4
    lastM = (((pa >> EN_W_B_M) & 1) << 1) | ((pa >> EN_W_A_M) & 1);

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

    OCR3A = speed; // sætter hastigheden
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
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {p = posK;}
    return p;
}

bool IF_GribeArm::moveToM(int32_t target, int16_t speed){
    constexpr uint16_t timeoutMs = 3000;
    
    int32_t err = target - getPosM();
    if (err == 0) return true; //er allerde der
    
    int8_t dir = (err > 0) ? 1 : -1; //retning om moteren kør forlæns eller baglæns

    setMotorM(dir * speed); //sætter hastighed på motoren den rigtige vej

    for (uint16_t t = 0; t < timeoutMs; t++)
    {
        err = target - getPosM();
        if ((dir > 0 && err <= 0) || (dir < 0 && err >= 0)){
            setMotorM(0); //nået target
            return true;
        }
        delay(1);
    }

    setMotorM(0);
    return false; //timeout

}

bool IF_GribeArm::moveToK(int32_t target, int16_t speed){
    constexpr uint16_t timeoutMs = 3000;
    
    int32_t err = target - getPosK();
    if (err == 0) return true; //er allerde der
    
    int8_t dir = (err > 0) ? 1 : -1; //retning om moteren kør forlæns eller baglæns

    setMotorK(dir * speed); //sætter hastighed på motoren den rigtige vej

    for (uint16_t t = 0; t < timeoutMs; t++)
    {
        err = target - getPosK();
        if ((dir > 0 && err <= 0) || (dir < 0 && err >= 0)){
            setMotorK(0); //nået target
            return true;
        }
        delay(1);
    }

    setMotorK(0);
    return false; //timeout
}

//retunere stadie på limit knap
bool IF_GribeArm::home_limit_state(){ return !(PINC & (1 << home_lim));} 
//retunere stadie på klo knap
bool IF_GribeArm::knp_klo_state(){ return !(PINE & (1 << knp_klo));} 


//******************Hoved funktioner*****************/
bool IF_GribeArm::home(){

    constexpr uint16_t timeoutMs = 3000;

    bool kloHomed = false;
    bool armHomed = false;

    setMotorM(std_speed_slow); //ændre fortegn hvis køre den forkerte vej
    setMotorK(std_speed_slow); //ændre fortegn hvis køre den forkerte vej

    for (uint16_t t = 0; t < timeoutMs && !(kloHomed && armHomed); t++)
    {
        
        if (!armHomed && home_limit_state()){ //hvis kontakt er trykket
            setMotorM(0); //nået target
            ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {posM = 0;}
            armHomed = true;
        }

        if (!kloHomed && home_limit_state()){ //hvis kontakt er trykket 
            setMotorK(0); //nået target
            ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {posK = 0;}
            kloHomed = true;
        }
        delay(1);
    }  

    setMotorM(0); // timeout hvis den ikke når knappen indefor 
    setMotorK(0);
    return kloHomed && armHomed;
}

void IF_GribeArm::gripContainer(){
    constexpr uint16_t timeoutMs = 3000;

    setMotorK(std_speed); //ændre fortegn hvis køre den forkerte vej

    for (uint16_t t = 0; t < timeoutMs; t++){
        if (knp_klo_state()){ //kontakt er trykket
            setMotorK(std_speed_slow); //nået target
            break;
        }
        delay(1);
    }  
}

//slipper affaldsbeholder
void IF_GribeArm::releaseContainer(){moveToK(open_K, std_speed);}

//går til max position
void IF_GribeArm::liftContainer() {moveToM(max_offset_M, std_speed);}

//retunere til 0 position
void IF_GribeArm::putDownContainer() {moveToM(nul_offset_M, std_speed);}

//Ryster affaldsbeholder
void IF_GribeArm::shakeContainer(){
    
    int32_t pos = getPosM(); //gemmer start positionen
    constexpr int8_t ryst_grader = 5; //antal grader der bliver rystet med
    constexpr int16_t speed = 120;

    for (uint8_t i = 0; i<5; i++){
        if (!moveToM(pos-ryst_grader, speed)) break; //bryder løkken hvis den fejler move
        if (!moveToM(pos+ryst_grader, speed)) break;
    }

    moveToM(pos, speed); //tilbage til start position
}



