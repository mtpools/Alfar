#include <avr/io.h>
#include "timerISRfaster.h" 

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

//________________________________________________________________________________
// Tick Functions and Variables


//  volatile unsigned long tuningWord1
/*
so my idea is to have the DDS run in the timerISR so that I can have a consistent sample
rate, and the controls run in the while(1). but the controls can change the tuning words,
so therefore they have to be volatile
*/

// the count would not need to be a power of two either, we could 
// to set whatever bit length for the phase accumulator seems to work the best
// e.g count = (count + stepSize) % 2^n
unsigned short count1, count2, count3 = 0;
unsigned short stepSize1 = 428, stepSize2 = 540, stepSize3 = 643;
enum PHASE_ACCUMULATOR_STATES {counting};
int phaseAccumulatorTick(int state) {

    switch(state) {
        case counting : state = counting; break; 
    }

    switch(state) {
        case counting :
            count1 += stepSize1;
            count2 += stepSize2;
            count3 += stepSize3;
            break;
    }

    return state;
}

// Could use a mux to choose between sine, or sawtooth, or square waves??
// int muxTick(int state) {}



unsigned char amplitude1 = 0;
unsigned char amplitude2 = 0;
unsigned char amplitude3 = 0;
enum PHASE_TO_AMPLITUDE_STATES {map};
int phaseToAmp(int state) {

    switch(state) {
        case map : state = map; break;
    }

    switch(state) {
        case map :
        amplitude1 = LUT[(count1 >> 8)];
        //amplitude2 = LUT[(count2 >> 8)];
        //amplitude3 = LUT[(count3 >> 8)];
        break;
    }

    return state;
}
enum SUM_STATES {sum};
unsigned char signal = 0;
int summation(int state) {
    switch(state) {
        case sum: state = sum; break;
    }

    switch(state) {
        case sum : 
            signal = amplitude1; // 86 / 256 = 1/3
            //sounds chunky
    }
 

    return state;
}

enum OUTPUT_STATES {output};
int outputTick(int state) {

    switch(state) {
        case output : state = output; break;
    }
    
    switch(state) {
        case output :
        // later we might only want the upper byte of count
        // PORTD = (PORTD & 0x03) | ((char) count << 2);
        // PORTB = (PORTB & 0xFC) | ((char) count >> 6);

        PORTD = (PORTD & 0x03) | (signal << 2);
        PORTB = (PORTB & 0xFC) | (signal >> 6);
        

    }
    
    return state;
}

//________________________________________________________________________________
//MAIN BODY
const unsigned char NUM_TASKS = 4;
task tasks[NUM_TASKS] {
    {  
        .state = counting,
        .period = 1,
        .elapsedTime = 1,
        .TickFct = &phaseAccumulatorTick
    },{
        .state = map,
        .period = 1,
        .elapsedTime = 1,
        .TickFct = &phaseToAmp
    },{
        .state = sum,
        .period = 1,
        .elapsedTime = 1,
        .TickFct = &summation
    },{
        .state = output,
        .period = 1,
        .elapsedTime = 1,
        .TickFct = &outputTick
    }
};

void TimerISR() {
  for (unsigned int i = 0; i < NUM_TASKS; i++) {
    if (tasks[i].elapsedTime == tasks[i].period) {
      tasks[i].state = tasks[i].TickFct(tasks[i].state);
      tasks[i].elapsedTime = 0;
    }
    tasks[i].elapsedTime += 1;
  }
}

int main(void) {

DDRB = 0xFF;
PORTB = 0x00;

DDRC = 0xFF;
PORTC = 0x00;

DDRD = 0xFF;
PORTD = 0x00;

// ADC_init();

TimerSet(1); // tick every 25us??
TimerOn();

while(1) {}
}