#include <avr/io.h>
#include "usart.h"

/*
Script for the Elegoo Nano that drives the LCD display, 
with data from Alfar sent over UART.


*/

#include "timerISR.h"
#include "periph.h"
#include "LCD.h"
///////////////////////////////////////////////////////


 typedef struct _task{
   // Tasks should have members that include: state, period,
   // a measurement of elapsed time, and a function pointer.
   signed char state;  //Task's current state
   unsigned long period;  //Task period
   unsigned long elapsedTime; //Time elapsed since last task tick
   int (*TickFct)(int);  //Task tick function
} task;

//_____________________________________________________
/////////////// Global Variables & Macros /////////////

const unsigned short GCD_PERIOD = 100;

//_____________________________________________________
//////////////////// TICK FUNCTIONS ///////////////////


char* chordNames[] = {
    "C(add9)", "Cmaj9", "D/F#", "Em(add9)", "G(add9)", "Dsus4", "G/B", "Am9", "Bm7",
    "Cmaj7(#11)", "Dsus2", "Gmaj7/B", "Am7(add11)", "Em9", "B7sus4", "G(add9)", "F#m7b5", "B7",
    "D(add9)", "Dmaj9", "E/G#", "F#m11", "A(add9)", "Esus4", "A/C#", "Bm9", "C#m7"
};
char* waveformsNames[] {
 "Triangle", "Vosim", "PD Sawtooth", "Wavefolded Sine"
};
unsigned char chordIndex = 0;
unsigned char waveformIndex = 0;
enum LCD_STATES {LCD_start, UL, UR, BR, BL};
int LCD_Tick(int state) {

    switch(state) {
        case BL : 
            state = BL; 
            break;
    }

    switch(state) {
        case BL : 
            lcd_clear();
            lcd_goto_xy(0,0);
            lcd_write_str(waveformsNames[waveformIndex]);
            lcd_goto_xy(1,0);
            lcd_write_str(chordNames[chordIndex]);
            break;
            
    }

    return state;
}
unsigned char packet = 0;
enum uartGetStates {s0};
int uartGET(int state) {
    if (USART_HasReceived()) {
        packet = UDR0;
        }    

        chordIndex = packet & 0x1F;
        waveformIndex = (packet & 0x60) >> 5;

    return state;
}



//_____________________________________________________
/////////////////////// MAIN //////////////////////////

const char NUM_TASKS = 2;
task tasks[] = {
    {
        .state = s0,
        .period = 100,
        .elapsedTime = 100,
        .TickFct = &uartGET
    },{
        .state = BL,
        .period  = 100,
        .elapsedTime = 100,
        .TickFct  = &LCD_Tick,
    } 
};


// TODO: create task list

void TimerISR() {
    for (unsigned char i = 0; i < NUM_TASKS; i++) {
        if ( tasks[i].elapsedTime == tasks[i].period) {
            tasks[i].state = tasks[i].TickFct(tasks[i].state);
            tasks[i].elapsedTime = 0;
        } 
        tasks[i].elapsedTime += GCD_PERIOD;
    } 
}

int main(void) {

    // ports
    DDRB = 0xFF;
    PORTB = 0x00;
    DDRC = 0xFF;
    PORTC = 0x00;
    DDRD = 0xFF;
    PORTD = 0x00;
    

    // init
    TimerSet(GCD_PERIOD);
    TimerOn();

    lcd_init();
    initUSART();

    while(1) {}
}
