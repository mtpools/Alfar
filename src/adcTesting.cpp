#include <avr/io.h>
#include "timerISR.h"
#include "serialATmega.h"
#include "periph.h"


unsigned int ADC_read(unsigned char chnl){
  	uint8_t low, high;

  	ADMUX  = (ADMUX & 0xF8) | (chnl & 7);
  	ADCSRA |= 1 << ADSC ;
  	while((ADCSRA >> ADSC)&0x01){}
  
  	low  = ADCL;
	high = ADCH;

	return ((high << 8) | low) ;
}

void TimerISR() {
    serial_println(ADC_read(5));
    serial_println(ADC_read(4));
}

int main(void) {

    DDRB = 0xFF;
    PORTD = 0x00;

    DDRC = 0x00;
    PORTC = 0xFF;

    DDRD = 0xFF;
    PORTD = 0x00;
    // init

    ADC_init();
    serial_init(9600);

    TimerSet(500);
    TimerOn();

    while(1) {}
}