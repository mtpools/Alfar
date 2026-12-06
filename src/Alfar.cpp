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


//________________________________________________________________________________
// Tick Functions and Variables

// the count would not need to be a power of two either, we could 
// to set whatever bit length for the phase accumulator seems to work the best
// e.g count = (count + stepSize) % 2^n

#define CHANNEL_5 5
#define CHANNEL_4 4

uint8_t low, high; // for ADC_read
unsigned short xRead = 0;
unsigned short yRead = 0;


volatile short stepSize1 = 0, stepSize2 = 0, stepSize3 = 0, stepSize4 = 0;

void ReadAndMap() {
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
      stepSize1 = tuningWordOneLUT[1];
      stepSize2 = tuningWordTwoLUT[1];
      stepSize3 = tuningWordThreeLUT[1];
      stepSize4 = tuningWordFourLUT[1];
    }
    else if (682 > xRead && xRead >= 341) {
      stepSize1 = tuningWordOneLUT[2];
      stepSize2 = tuningWordTwoLUT[2];
      stepSize3 = tuningWordThreeLUT[2];
      stepSize4 = tuningWordFourLUT[2];
    } 
    else if (341 > xRead){
      stepSize1 = tuningWordOneLUT[3];
      stepSize2 = tuningWordTwoLUT[3];
      stepSize3 = tuningWordThreeLUT[3];
      stepSize4 = tuningWordFourLUT[3];
    } 
  }
  else if (682 > yRead && yRead >= 341) {
    if (xRead >= 682) {
      stepSize1 = tuningWordOneLUT[8];
      stepSize2 = tuningWordTwoLUT[8];
      stepSize3 = tuningWordThreeLUT[8];
      stepSize4 = tuningWordFourLUT[8];
    }
    else if (682 > xRead && xRead >= 341) {
      stepSize1 = tuningWordOneLUT[0];
      stepSize2 = tuningWordTwoLUT[0];
      stepSize3 = tuningWordThreeLUT[0];
      stepSize4 = tuningWordFourLUT[0];
    } 
    else if (341 > xRead){
      stepSize1 = tuningWordOneLUT[4];
      stepSize2 = tuningWordTwoLUT[4];
      stepSize3 = tuningWordThreeLUT[4];
      stepSize4 = tuningWordFourLUT[4];
    }
  } 
  else if (341 > yRead){
    if (xRead >= 682) {
      stepSize1 = tuningWordOneLUT[7];
      stepSize2 = tuningWordTwoLUT[7];
      stepSize3 = tuningWordThreeLUT[7];
      stepSize4 = tuningWordFourLUT[7];
    }
    else if (682 > xRead && xRead >= 341) {
      stepSize1 = tuningWordOneLUT[6];
      stepSize2 = tuningWordTwoLUT[6];
      stepSize3 = tuningWordThreeLUT[6];
      stepSize4 = tuningWordFourLUT[6];
    } 
    else if (341 > xRead){
      stepSize1 = tuningWordOneLUT[5];
      stepSize2 = tuningWordTwoLUT[5];
      stepSize3 = tuningWordThreeLUT[5];
      stepSize4 = tuningWordFourLUT[5];
    }
  }

}

#define BUTTON (PINC & 0x08)
unsigned char enable = 0;
enum BUTTON_STATES {s0, s1, s2, s3} button_state;
void buttonTick() {

  switch(button_state) { // transitions
    case s0 : 
      if (BUTTON) {
        button_state = s1;
      } else {
        button_state = s0;
      } break;
    case s1 : 
      if (BUTTON) {
        button_state = s1;
      } else {
        button_state = s2;
      } break;
    case s2 : 
      if (BUTTON) {
        button_state = s3;
      } else {
        button_state = s2;
      } break;
    case s3 : 
      if (BUTTON) {
        button_state = s3;
      } else {
        button_state = s0;
      } break;
  }

  switch(button_state) { // state actions
    case s0 : 
      enable = 0;
      break;
    case s1 : break;
    case s2 : 
      enable = 1;
      break;
    case s3 : break;
  }
}

void uartSend() {

  static unsigned char i = 0;

  if (USART_IsSendReady()) {
    UDR0 = i;
    ++i;
  }


}


unsigned char* LUT = triangleLUT;
unsigned short count1, count2, count3, count4 = 0;
unsigned char signal = 0;
unsigned short i = 4000; // 4000 ticks at a rate of 25us per tick
                         // gives a 100ms period
unsigned short j = 20000;


// I am going to have to use the task schedular for my final project eventually

void TimerISR() {
  PORTB |= (1 << PB3); // instructions start 

  /////////////////////////////////////////////////////////////////
  // Direct Digital Sythesis: Every Tick //////////////////////////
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
  /////////////////////////////////////////////////////////////////
  ///////////////////////////////////////////////////////////////// 


    if (i >= 4000) { // gotta adjust this since I changed sample frequency
      ReadAndMap();
      buttonTick();
      i = 0;
    }
    i++;

    if (j >= 20000) {
      uartSend();
    }

  PORTB &= ~(1 << PB3); // instructions end
}

void initPorts() {
  DDRB = 0xFF; // all outputs
  PORTB = 0x00;

  DDRC = 0x00; // all inputs
  PORTC = 0xFF;

  DDRD = 0xFF; // all ouputs
  PORTD = 0x00;
}


int main(void) {

button_state = s0;

initPorts();
ADC_init();
initUSART();

TimerSet(1); // tick every 50us
TimerOn();

while(1) {}
}