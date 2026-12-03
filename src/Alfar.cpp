#include <avr/io.h>
#include "timerISRfaster.h" 
#include "periph.h"
#include "lookUps.h"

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


volatile short stepSize1 = 0, stepSize2 = 0, stepSize3 = 0;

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

  if (xRead < 530) {
    // F major
    if (yRead < 534) {
      stepSize1 = 572; stepSize2 = 721; stepSize3 = 858;
    }
    // C major
    else if (yRead > 554) {
      stepSize1 = 428; stepSize2 = 540; stepSize3 = 642;
    }
  }
  else if(xRead > 550) {
    // A minor
    if (yRead < 534) {
      stepSize1 = 360; stepSize2 = 429; stepSize3 = 540;
    }
    // G major
    else if (yRead > 554) {
      stepSize1 = 322; stepSize2 = 404; stepSize3 = 481;
    }
  // for now the center of the joyStick is a deadzone until I program,
  // some controls for turning the direct digital sythesis on an off
  } else {
    stepSize1 = 0; stepSize2 = 0; stepSize3 = 0;
  }
}




unsigned char* LUT = triangleLUT;
unsigned short count1, count2, count3 = 0;

unsigned char signal = 0;
unsigned short i = 4000; // 4000 ticks at a rate of 25us per tick
                         // gives a 100ms period


void TimerISR() {
  PORTB |= (1 << PB5); // instructions start 

  /////////////////////////////////////////////////////////////////
  // Direct Digital Sythesis: Every Tick //////////////////////////
  count1 += stepSize1;  
  count2 += stepSize2;
  count3 += stepSize3;

  unsigned short sum = (unsigned short)LUT[count1 >> 8]
                      + (unsigned short)LUT[count2 >> 8]
                      + (unsigned short)LUT[count3 >> 8];

  unsigned char signal = (sum * 85) >> 8;

  PORTD = (PORTD & 0x03) | (signal << 2);
  PORTB = (PORTB & 0xFC) | (signal >> 6);
  /////////////////////////////////////////////////////////////////
  ///////////////////////////////////////////////////////////////// 


    if (i >= 4000) {
      ReadAndMap();
      i = 0;
    }
    i++;

  PORTB &= ~(1 << PB5); // instructions end
}

void initPorts() {
  DDRB = 0xFF;
  PORTB = 0x00;

  DDRC = 0x00;
  PORTC = 0xFF;

  DDRD = 0xFF;
  PORTD = 0x00;
}

int main(void) {

initPorts();
ADC_init();

TimerSet(1); // tick every 25us??
TimerOn();

while(1) {}
}