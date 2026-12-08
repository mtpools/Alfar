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
unsigned short stepSize1 = 0, stepSize2 = 0, stepSize3 = 0, stepSize4 = 0;
unsigned char index = 0;
enum JOYSTICK_STATES {rm};
int joystickTick(int state);

#define BUTTON (PINC & 0x08)
unsigned char enableDDS = 0;
enum BUTTON_STATES {s0, s1, s2, s3};
int JoyStickButtonTIck(int state);

#define SWITCH1 (PINB & 0x10)
#define SWITCH2 (PINB & 0x20)
unsigned char* LUT = triangleLUT;
enum MUX_STATES {mux}; 
int lookUpMUX(int state);

#define MODE_BUTTON (PINB & 0x08)
unsigned char sequencerEnable = 0;
enum MODES {chord, arpeggio}; // not used
int modeSelectTick(int state);

unsigned short duration = 500; // value comes from other microcontroler
enum BEATS {beat1, beat2, beat3, beat4} beat;
int sequencerTick(int state);

unsigned short count1, count2, count3, count4 = 0;
unsigned char signal = 0;
unsigned short sum = 0;
enum DDS_STATES {ddsOff, ddsChord, ddsArp};
int ddsTick(int state);

#define SELECT1 (PINC & 0x01)
#define SELECT2 (PINC & 0x02) 
#define SELECT3 (PINC & 0x04)
unsigned char offset = 0; // +0 for first set of chords. +9 for second etc.
enum SET_SELECT_STATES {set1, set2, set3};
int setSelectTick(int state);

enum UART_STATES {send};
int uartTick(int state); 

const unsigned char NUM_TASKS = 8;
task tasks[NUM_TASKS] = {
  {
    .state = set1,
    .period = 4000,
    .elapsedTime = 4000,
    .TickFct = & setSelectTick
  },{
    .state = mux,
    .period = 2000,
    .elapsedTime = 2000,
    .TickFct = &lookUpMUX
  },{
    .state = s0,
    .period = 2000,
    .elapsedTime = 2000,
    .TickFct = &modeSelectTick
  },{
    .state = beat1,
    .period = 20,
    .elapsedTime = 20,
    .TickFct = &sequencerTick,
  },{
    .state = ddsOff,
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
    .period = 2000,
    .elapsedTime = 2000,
    .TickFct = &JoyStickButtonTIck
  },{
    .state = send,
    .period = 2000,
    .elapsedTime = 2000,
    .TickFct = &uartTick
  }
};

void TimerISR() {
  PORTB |= (1 << PB2); // instructions start 

  for (unsigned char i = 0; i < NUM_TASKS; i++) {
        if ( tasks[i].elapsedTime == tasks[i].period) {
            tasks[i].state = tasks[i].TickFct(tasks[i].state);
            tasks[i].elapsedTime = 0;
        } 
        tasks[i].elapsedTime += GCD_PERIOD;
    } 

  PORTB &= ~(1 << PB2); // instructions end
}

void initPorts() {
  DDRB = 0x07; // all outputs, will have to changed when I add LUT mux
  PORTB = 0xF8;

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

int modeSelectTick(int state) {

  switch(state) { // transitions
  case s0 : 
    if (MODE_BUTTON) {
      state = s1;
    } else {
      state = s0;
    } break;
  case s1 : 
    if (MODE_BUTTON) {
      state = s1;
    } else {
      state = s2;
    } break;
  case s2 : 
    if (MODE_BUTTON) {
      state = s3;
    } else {
      state = s2;
    } break;
  case s3 : 
    if (MODE_BUTTON) {
      state = s3;
    } else {
      state = s0;
    } break;
}

switch(state) { // state actions
  case s0 : 
    sequencerEnable = 0;
    break;
  case s1 : break;
  case s2 : 
    sequencerEnable = 1;
    break;
  case s3 : break;
}

return state;

}

int sequencerTick(int state) {

  static unsigned short i = 0;

  switch(state) { // state transitions
    case beat1:
      if (!sequencerEnable) {
        state = beat1;
        beat = beat1;
        i = 0;
      } else if(i < duration) {
        state = beat1;
        beat = beat1;
        ++i;
      } else if (i >= duration) {
        state = beat2;
        beat = beat2;
        i = 0;
      } break;
    case beat2:
      if (!sequencerEnable) {
        state = beat1;
        beat = beat1;
        i = 0;
      } else if(i < duration) {
        state = beat2;
        beat = beat2;
        ++i;
      } else if (i >= duration) {
        state = beat3;
        beat = beat3;
        i = 0;
      } break;
    case beat3:
      if (!sequencerEnable) {
        state = beat1;
        beat = beat1;
        i = 0;
      } else if(i < duration) {
        state = beat3;
        beat = beat3;
        ++i;
      } else if (i >= duration) {
        state = beat4;
        beat = beat4;
        i = 0;
       } break;
    case beat4:
      if (!sequencerEnable) {
        state = beat1;
        beat = beat1;
        i = 0;
      } else if(i < duration) {
        state = beat4;
        beat = beat4;
        ++i;
      } else if (i >= duration) {
        state = beat1;
        beat = beat1;
        i = 0;
      } break;
  }

  switch(state) { // state actions
    default : break;
  }

  return state;
}

int ddsTick(int state) { //direct digital synthesis

  count1 += stepSize1; // engine
  count2 += stepSize2;
  count3 += stepSize3;
  count4 += stepSize4;
                    
  switch(state) {
    case ddsOff:
      if (!enableDDS) {
        state = ddsOff;
      } else if (sequencerEnable) {
        state = ddsArp;
      } else {
        state = ddsChord;
      } break;
    case ddsChord : 
      if (!enableDDS) {
        state = ddsOff;
      } else if (sequencerEnable) {
        state = ddsArp;
      } else {
        state = ddsChord;
      } break;
    case ddsArp:
      if (!enableDDS) {
        state = ddsOff;
      } else if (sequencerEnable) {
        state = ddsArp;
      } else {
        state = ddsChord;
      } break;
  }

  switch(state) {
    case ddsOff :
      signal = 0;
      break;
    case ddsChord :
      sum = (unsigned short)LUT[count1 >> 8]
                         + (unsigned short)LUT[count2 >> 8]
                         + (unsigned short)LUT[count3 >> 8]
                         + (unsigned short)LUT[count4 >> 8];
      signal = (unsigned char) ((sum * 64) >> 8); 
      break;
    case ddsArp :
      if (beat == beat1) {
        signal = LUT[count1 >> 8];
      } else if (beat == beat2) {
        signal = LUT[count2 >> 8];
      } else if ( beat == beat3) {
        signal = LUT[count3 >> 8];
      } else if (beat == beat4) {
        signal = LUT[count4 >> 8];
      }break;
  }

  PORTD = (PORTD & 0x03) | (signal << 2); // waveform on pins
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
      index = 1;
    }
    else if (682 > xRead && xRead >= 341) {
      index = 2;
    } 
    else if (341 > xRead){
      index = 3;
    } 
  }
  else if (682 > yRead && yRead >= 341) {
    if (xRead >= 682) {
      index = 8;
    }
    else if (682 > xRead && xRead >= 341) {
      index = 0;
    } 
    else if (341 > xRead){
      index = 4;
    }
  } 
  else if (341 > yRead){
    if (xRead >= 682) {
      index = 7;
    }
    else if (682 > xRead && xRead >= 341) {
      index = 6;
    } 
    else if (341 > xRead){
      index = 5;
    }
  }

  if (beat == beat1) {
    stepSize1 = tuningWordOneLUT[index + offset];
    stepSize2 = tuningWordTwoLUT[index + offset];
    stepSize3 = tuningWordThreeLUT[index + offset];
    stepSize4 = tuningWordFourLUT[index + offset];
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

int JoyStickButtonTIck(int state) {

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
      enableDDS = 0;
      break;
    case s1 : break;
    case s2 : 
      enableDDS = 1;
      break;
    case s3 : break;
  }

  return state;
}

int lookUpMUX(int state) {

  switch(state) {
    case mux : break;
  }

  switch(state) {
    case mux : 
      if (!SWITCH1 && !SWITCH2) {
        LUT = triangleLUT;
      } else if (!SWITCH1 && SWITCH2) {
        LUT = pdSawLUT;
      } else if (SWITCH1 && !SWITCH2) {
        LUT = vosimLUT;
      } else if (SWITCH1 && SWITCH2) {
        LUT = wavefoldLUT;
      }
  }

  return state;
}

int uartTick(int state) {

  static unsigned char packet = 0;
  packet = index + offset;
  packet = packet | (SWITCH1 << 1) | (SWITCH2  << 1) | (enableDDS << 7);


  if (USART_IsSendReady()) {
    UDR0 = packet;

  }

  if (USART_HasReceived()) {
        duration = (unsigned short) UDR0 * 80;
    }   


  return state;
}