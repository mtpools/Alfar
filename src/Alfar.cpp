#include <avr/io.h>
#include "timerISRfaster.h" 
#include "periph.h"
#include "lookUps.h"
#include "usart.h"

 typedef struct task{
   // Tasks should have members that include: state, period,
   // a measurement of elapsed time, and a function pointer.
   signed char state;  //Task's current state
   unsigned long period;  //Task period
   unsigned long elapsedTime; //Time elapsed since last task tick
   int (*TickFct)(int);  //Task tick function
} task;
unsigned char GCD_PERIOD = 1;

//________________________________________________________________________________
// Tick Functions and Variables

// the count would not need to be a power of two either, we could 
// to set whatever bit length for the phase accumulator seems to work the best
// e.g count = (count + stepSize) % 2^n

#define CHANNEL_5 5
#define CHANNEL_4 4
uint8_t low, high; // for ADC_read
unsigned short xRead = 0, yRead = 0;
unsigned stepSize1 = 0, stepSize2 = 0, stepSize3 = 0, stepSize4 = 0;
enum JOYSTICK_STATES {rm};
int joystickTick(int state);

#define BUTTON (PINC & 0x08)
unsigned char enable = 0;
enum BUTTON_STATES {s0, s1, s2, s3};
int buttonTick(int state);

unsigned char* LUT = triangleLUT;
unsigned short count1, count2, count3, count4 = 0;
unsigned char signal = 0;
enum DDS_STATES {dds};
int ddsTick(int state);

#define SELECT1 (PINC & 0x01)
#define SELECT2 (PINC & 0x02) 
#define SELECT3 (PINC & 0x04)
unsigned char offset = 0; // +0 for first set of chords. +9 for second etc.
enum SET_SELECT_STATES {set1, set2, set3};
int setSelectTick(int state);

enum UART_SEND_STATES {send};
int uartSend(int state); 

const unsigned char NUM_TASKS = 5;
task tasks[NUM_TASKS] = {
  {
    .state = set1,
    .period = 4000,
    .elapsedTime = 4000,
    .TickFct = & setSelectTick
  },{
    .state = dds,
    .period = 1,
    .elapsedTime = 1,
    .TickFct = &ddsTick
  },{
    .state = rm,
    .period = 4000,
    .elapsedTime = 4000,
    .TickFct = &joystickTick
  },{
    .state = s0,
    .period = 4000,
    .elapsedTime = 4000,
    .TickFct = &buttonTick
  },{
    .state = send,
    .period = 20000,
    .elapsedTime = 20000,
    .TickFct = &uartSend
  }
};

void TimerISR() {
  PORTB |= (1 << PB3); // instructions start 

  for (unsigned char i = 0; i < NUM_TASKS; i++) {
        if ( tasks[i].elapsedTime == tasks[i].period) {
            tasks[i].state = tasks[i].TickFct(tasks[i].state);
            tasks[i].elapsedTime = 0;
        } 
        tasks[i].elapsedTime += GCD_PERIOD;
    } 

  PORTB &= ~(1 << PB3); // instructions end
}

void initPorts() {
  DDRB = 0xFF; // all outputs, will have to changed when I add LUT mux
  PORTB = 0x00;

  DDRC = 0x00; // all inputs
  PORTC = 0xFF;

  DDRD = 0xFF; // all ouputs
  PORTD = 0x00;
}


int main(void) {

initPorts();
ADC_init();
initUSART();

TimerSet(GCD_PERIOD); // tick every 50us
TimerOn();

while(1) {}
}

int ddsTick(int state) { //direct digital synthesis
  count1 += stepSize1;  
  count2 += stepSize2;
  count3 += stepSize3;
  count4 += stepSize4;
                    
  // TODO: Change amount we bit shift by depending on if we have 
  // three or four notes
  if (stepSize4) {
    unsigned short sum = (unsigned short)LUT[count1 >> 8]
                      + (unsigned short)LUT[count2 >> 8]
                      + (unsigned short)LUT[count3 >> 8]
                      + (unsigned short)LUT[count4 >> 8];
    signal = (unsigned char) ((sum * 64) >> 8) * enable;  
  } else {
    unsigned short sum = (unsigned short)LUT[count1 >> 8]
                      + (unsigned short)LUT[count2 >> 8]
                      + (unsigned short)LUT[count3 >> 8];
    signal = (unsigned char) ((sum * 85) >> 8) * enable;
  }

  PORTD = (PORTD & 0x03) | (signal << 2);
  PORTB = (PORTB & 0xFC) | (signal >> 6);
  return state;
}

int joystickTick(int state) {
  // this function reads the inputs and makes the 
  // corresponding changes to local variables.
  // All done in one function in order to reduce
  // function calls

  /////////////////////////////////////////////////////////////////
  // Analog Read //////////////////////////////////////////////////
  ADMUX  = (ADMUX & 0xF8) | (CHANNEL_5 & 7);
  ADCSRA |= 1 << ADSC ;
  while((ADCSRA >> ADSC)&0x01){}

  low  = ADCL;
  high = ADCH;

  xRead = ((high << 8) | low) ;

  ADMUX  = (ADMUX & 0xF8) | (CHANNEL_4 & 7);
  ADCSRA |= 1 << ADSC ;
  while((ADCSRA >> ADSC)&0x01){}

  low  = ADCL;
  high = ADCH;

  yRead = ((high << 8) | low);
  /////////////////////////////////////////////////////////////////
  ///////////////////////////////////////////////////////////////// 


  /*
  ADC returns value between 0 and 1023
  The Joystick outputs two analog signals
  if we divide the interval [0, 1023] (which is a subset of the natural numbers)
  we get:
  [0, 341)
  [341, 682)
  [682, 1023]

  since we have two analog signals, we can divide a square
  with side lengths 1023 into a 9 box grid,
  each box corresponds to a chord
  */

  if (yRead >= 682) {
    if (xRead >= 682) {
      stepSize1 = tuningWordOneLUT[1 + offset];
      stepSize2 = tuningWordTwoLUT[1+ offset];
      stepSize3 = tuningWordThreeLUT[1+ offset];
      stepSize4 = tuningWordFourLUT[1+ offset];
    }
    else if (682 > xRead && xRead >= 341) {
      stepSize1 = tuningWordOneLUT[2+ offset];
      stepSize2 = tuningWordTwoLUT[2+ offset];
      stepSize3 = tuningWordThreeLUT[2+ offset];
      stepSize4 = tuningWordFourLUT[2+ offset];
    } 
    else if (341 > xRead){
      stepSize1 = tuningWordOneLUT[3+ offset];
      stepSize2 = tuningWordTwoLUT[3+ offset];
      stepSize3 = tuningWordThreeLUT[3+ offset];
      stepSize4 = tuningWordFourLUT[3+ offset];
    } 
  }
  else if (682 > yRead && yRead >= 341) {
    if (xRead >= 682) {
      stepSize1 = tuningWordOneLUT[8+ offset];
      stepSize2 = tuningWordTwoLUT[8+ offset];
      stepSize3 = tuningWordThreeLUT[8+ offset];
      stepSize4 = tuningWordFourLUT[8+ offset];
    }
    else if (682 > xRead && xRead >= 341) {
      stepSize1 = tuningWordOneLUT[0+ offset];
      stepSize2 = tuningWordTwoLUT[0+ offset];
      stepSize3 = tuningWordThreeLUT[0+ offset];
      stepSize4 = tuningWordFourLUT[0+ offset];
    } 
    else if (341 > xRead){
      stepSize1 = tuningWordOneLUT[4+ offset];
      stepSize2 = tuningWordTwoLUT[4+ offset];
      stepSize3 = tuningWordThreeLUT[4+ offset];
      stepSize4 = tuningWordFourLUT[4+ offset];
    }
  } 
  else if (341 > yRead){
    if (xRead >= 682) {
      stepSize1 = tuningWordOneLUT[7+ offset];
      stepSize2 = tuningWordTwoLUT[7+ offset];
      stepSize3 = tuningWordThreeLUT[7+ offset];
      stepSize4 = tuningWordFourLUT[7+ offset];
    }
    else if (682 > xRead && xRead >= 341) {
      stepSize1 = tuningWordOneLUT[6+ offset];
      stepSize2 = tuningWordTwoLUT[6+ offset];
      stepSize3 = tuningWordThreeLUT[6+ offset];
      stepSize4 = tuningWordFourLUT[6+ offset];
    } 
    else if (341 > xRead){
      stepSize1 = tuningWordOneLUT[5+ offset];
      stepSize2 = tuningWordTwoLUT[5+ offset];
      stepSize3 = tuningWordThreeLUT[5+ offset];
      stepSize4 = tuningWordFourLUT[5+ offset];
    }
  }

  return state;
}

int setSelectTick(int state) {

  // State transitions (only switch when a single select line is active)
  switch (state) {
    case set1:
      if (!SELECT1 && SELECT2 && !SELECT3) {
        state = set2;
      } else if (!SELECT1 && !SELECT2 && SELECT3) {
        state = set3;
      }
      break;

    case set2:
      if (SELECT1 && !SELECT2 && !SELECT3) {
        state = set1;
      } else if (!SELECT1 && !SELECT2 && SELECT3) {
        state = set3;
      }
      break;

    case set3:
      if (SELECT1 && !SELECT2 && !SELECT3) {
        state = set1;
      } else if (!SELECT1 && SELECT2 && !SELECT3) {
        state = set2;
      }
      break;

    default:
      state = set1;
      break;
  }

  // State actions
  switch (state) {
    case set1:
      offset = 0;
      break;
    case set2:
      offset = 9;
      break;
    case set3:
      offset = 18;
      break;
    default:
      break;
  }

  return state;
}

int buttonTick(int state) {

  switch(state) { // transitions
    case s0 : 
      if (BUTTON) {
        state = s1;
      } else {
        state = s0;
      } break;
    case s1 : 
      if (BUTTON) {
        state = s1;
      } else {
        state = s2;
      } break;
    case s2 : 
      if (BUTTON) {
        state = s3;
      } else {
        state = s2;
      } break;
    case s3 : 
      if (BUTTON) {
        state = s3;
      } else {
        state = s0;
      } break;
  }

  switch(state) { // state actions
    case s0 : 
      enable = 0;
      break;
    case s1 : break;
    case s2 : 
      enable = 1;
      break;
    case s3 : break;
  }

  return state;
}

int uartSend(int state) {

  static unsigned char i = 0;

  if (USART_IsSendReady()) {
    UDR0 = i;
    ++i;
  }

  return state;
}