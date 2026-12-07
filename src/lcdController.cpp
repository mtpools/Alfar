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

const unsigned short GCD_PERIOD = 500;

//_____________________________________________________
//////////////////// TICK FUNCTIONS ///////////////////

enum LCD_STATES {LCD_start, UL, UR, BR, BL};
char upperLeftTxt[] = "Hey Big Allan!\0";
char upperRightTxt[] = "Great Fun :D\0";
char bottomRightTxt[] = "WOOW :O\0";
char bottomLeftTxt[] = "I love CS/120B\0";

unsigned char recievedData = 0;

int LCD_Tick(int state) {

    static unsigned i = 0;

    switch(state) {
        case LCD_start : 
            //lcd_send_command(LCD_CMD_DISPLAY_CURSOR_NO_BLINK);
            state = UL; 
            break;
        case UL : 
            if (i < 1) {
                ++i;
            } else {
                state = UR; 
                lcd_clear();
                i = 0;
            } break;   
        case UR : 
            if (i < 1) {
                ++i;
            } else {
                state = BR; 
                lcd_clear();
                i = 0;
            } break;
        case BR : 
            if (i < 1) {
                ++i;
            } else {
                state = BL; 
                lcd_clear();
                i = 0;
            } break;
        case BL : 
            if (i < 1) {
                ++i;
            } else {
                state = UL; 
                lcd_clear();
                i = 0;
            } break;
        default: state = UR; 
    }

    switch(state) {
        case UL : 
            lcd_goto_xy(0,0);
            //lcd_write_str(upperLeftTxt); 
            lcd_write_character(recievedData);

            break;
        case UR :
            lcd_goto_xy(0,3);
            //lcd_write_str(upperRightTxt);
            lcd_write_character(recievedData);
            break;
        case BR : 
            lcd_goto_xy(1,8);
            //lcd_write_str(bottomRightTxt);
            lcd_write_character(recievedData);
            break;
        case BL : 
            lcd_goto_xy(1,0);
            //lcd_write_str(bottomLeftTxt);
            lcd_write_character(recievedData);
            break;
    }

    return state;
}
enum uartGetStates {s0};
int uartGET(int state) {
    if (USART_HasReceived()) {
        recievedData = UDR0;
        }    

    return state;
}



//_____________________________________________________
/////////////////////// MAIN //////////////////////////

const char NUM_TASKS = 2;
task tasks[] = {
    {
        .state = LCD_start,
        .period  = 1000,
        .elapsedTime = 1000,
        .TickFct  = &LCD_Tick,
    }, {
        .state = s0,
        .period = 1000,
        .elapsedTime = 1000,
        .TickFct = &uartGET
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
