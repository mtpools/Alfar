#include <avr/io.h>
#include "timerISRfaster.h" 
#include "periph.h"

 typedef struct task{
   // Tasks should have members that include: state, period,
   // a measurement of elapsed time, and a function pointer.
   signed char state;  //Task's current state
   unsigned long period;  //Task period
   unsigned long elapsedTime; //Time elapsed since last task tick
   int (*TickFct)(int);  //Task tick function
} task;

// LOOKUP TABLE GENERATOR:
// https://deepbluembedded.com/sine-lookup-table-generator-calculator/
const unsigned char LUT[] = {
128, 131, 134, 137, 140, 143, 146, 149, 152, 155, 158, 162, 165, 167, 170,
173, 176, 179, 182, 185, 188, 190, 193, 196, 198, 201, 203, 206, 208, 211,
213, 215, 218, 220, 222, 224, 226, 228, 230, 232, 234, 235, 237, 238, 240,
241, 243, 244, 245, 246, 248, 249, 250, 250, 251, 252, 253, 253, 254, 254,
254, 255, 255, 255, 255, 255, 255, 255, 254, 254, 254, 253, 253, 252, 251,
250, 250, 249, 248, 246, 245, 244, 243, 241, 240, 238, 237, 235, 234, 232,
230, 228, 226, 224, 222, 220, 218, 215, 213, 211, 208, 206, 203, 201, 198,
196, 193, 190, 188, 185, 182, 179, 176, 173, 170, 167, 165, 162, 158, 155,
152, 149, 146, 143, 140, 137, 134, 131, 128, 124, 121, 118, 115, 112, 109,
106, 103, 100, 97, 93, 90, 88, 85, 82, 79, 76, 73, 70, 67, 65,
62, 59, 57, 54, 52, 49, 47, 44, 42, 40, 37, 35, 33, 31, 29,
27, 25, 23, 21, 20, 18, 17, 15, 14, 12, 11, 10, 9, 7, 6,
5, 5, 4, 3, 2, 2, 1, 1, 1, 0, 0, 0, 0, 0, 0,
0, 1, 1, 1, 2, 2, 3, 4, 5, 5, 6, 7, 9, 10, 11,
12, 14, 15, 17, 18, 20, 21, 23, 25, 27, 29, 31, 33, 35, 37,
40, 42, 44, 47, 49, 52, 54, 57, 59, 62, 65, 67, 70, 73, 76,
79, 82, 85, 88, 90, 93, 97, 100, 103, 106, 109, 112, 115, 118, 121,
124};


// const unsigned char LUT[] = {
//   0,   2,   4,   6,   8,  10,  12,  14,  16,  18,  20,  22,  24,  26,  28,  30,
//   32,  34,  36,  38,  40,  42,  44,  46,  48,  50,  52,  54,  56,  58,  60,  62,
//   64,  66,  68,  70,  72,  74,  76,  78,  80,  82,  84,  86,  88,  90,  92,  94,
//   96,  98, 100, 102, 104, 106, 108, 110, 112, 114, 116, 118, 120, 122, 124, 126,
//   128, 129, 131, 133, 135, 137, 139, 141, 143, 145, 147, 149, 151, 153, 155, 157,
//   159, 161, 163, 165, 167, 169, 171, 173, 175, 177, 179, 181, 183, 185, 187, 189,
//   191, 193, 195, 197, 199, 201, 203, 205, 207, 209, 211, 213, 215, 217, 219, 221,
//   223, 225, 227, 229, 231, 233, 235, 237, 239, 241, 243, 245, 247, 249, 251, 253,
//   255, 253, 251, 249, 247, 245, 243, 241, 239, 237, 235, 233, 231, 229, 227, 225,
//   223, 221, 219, 217, 215, 213, 211, 209, 207, 205, 203, 201, 199, 197, 195, 193,
//   191, 189, 187, 185, 183, 181, 179, 177, 175, 177, 171, 169, 167, 165, 163, 161,
//   159, 157, 155, 153, 151, 149, 147, 145, 143, 141, 139, 137, 135, 133, 131, 129,
//   128, 126, 124, 122, 120, 118, 116, 114, 112, 110, 108, 106, 104, 102, 100,  98,
//   96,  94,  92,  90,  88,  86,  84,  82,  80,  78,  76,  74,  72,  70,  68,  66,
//   64,  62,  60,  58,  56,  54,  52,  50,  48,  46,  44,  42,  40,  38,  36,  34,
//   32,  30,  28,  26,  24,  22,  20,  18,  16,  14,  12,  10,   8,   6,   4,   2
// };

//________________________________________________________________________________
// Tick Functions and Variables


//  volatile unsigned long tuningWord1
/*
so my idea is to have the DDS run in the timerISR so that I can have a consistent sample
rate, and the controls run in the while(1). but the controls can change the tuning words,
so therefore they have to be volatile

I don't like this idea anymore, I'd prefer things remain in timerISR so that they,
can be synchronous
*/

// the count would not need to be a power of two either, we could 
// to set whatever bit length for the phase accumulator seems to work the best
// e.g count = (count + stepSize) % 2^n

#define CHANNEL_5 5
#define CHANNEL_4 4
unsigned short i = 4000; // incrementer for the analog reading
                        // 4000 is the number of 25us ticks needed to make
                        // 100ms

uint8_t low, high; // for ADC_read
unsigned short xRead = 0;
unsigned short yRead = 0;

unsigned short count1, count2, count3 = 0;
volatile short stepSize1 = 0, stepSize2 = 0, stepSize3 = 0;
unsigned char signal = 0;

void TimerISR() {

  PORTB |= (1 << PB5); // instructions start 

    //_______________________________________________________________________
    // DDS Task
    count1 += stepSize1;  
    count2 += stepSize2;
    count3 += stepSize3;

    unsigned short sum = (unsigned short)LUT[count1 >> 8]
                       + (unsigned short)LUT[count2 >> 8]
                       + (unsigned short)LUT[count3 >> 8];

    unsigned char signal = (sum * 85) >> 8;

    PORTD = (PORTD & 0x03) | (signal << 2);
    PORTB = (PORTB & 0xFC) | (signal >> 6);
    //_______________________________________________________________________
    // Analog Read

    if (i >= 4000) {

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

      yRead = ((high << 8) | low) ;

      i = 0;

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
    i++;
    //_______________________________________________________________________
    // Setting Tuning Words




    //_______________________________________________________________________

    /*can use if statements and counter variables to make a sort of task
    scheduler */

  /*

    use goto label: in order to skip some tasks, because perhaps if I am reading inputs,
    I do not want to be sending commands to the display, so that I can keep my runtime
    for the code in here below 25us
  
  */

  PORTB &= ~(1 << PB5); // instructions end
}

int main(void) {

DDRB = 0xFF;
PORTB = 0x00;

DDRC = 0x00;
PORTC = 0xFF;

DDRD = 0xFF;
PORTD = 0x00;

ADC_init();

TimerSet(1); // tick every 25us??
TimerOn();

while(1) {}
}