#include <avr/io.h>
#include <avr/interrupt.h>
#include <i2c_master.h>
#include <liquid_crystal_i2c.h>
#include <stdio.h>
#include <util/delay.h>

#define ADC_PIN 0

LiquidCrystalDevice_t disp;
char disp_text[2][17];
char a[8];
volatile uint16_t adcval = 69;

enum
{
	FanControl,
	LightControl
} Mode;

void nextMode()
{
	switch (Mode)
	{
	case FanControl:
		Mode = LightControl;
		break;
	case LightControl:
		Mode = FanControl;
		break;
	}
}

void initADC()
{
	ADMUX = 0b01000000;
	ADCSRA = 0b10101111;
	ADCSRB = 0;

	ADMUX |= (ADC_PIN & 0b00001111);
	ADCSRA |= (1 << 6);
}

void init_timer0()
{
	TCCR0A = 0b10100011; // pwm A, pwm B, wgm00 = wgm01 = 1 (pwm)
	TCCR0B = 0b00000001; // wgm02 (pwm), prescaler = 1;
}

void init_timer2()
{
	TCCR2A = 0b00000010; // ctc mode
	TCCR2B = 0b00000100; /// wgm22 = 0, pre = 256;
	OCR2A = 124;
	// f_interrupt = 1000hz
	TIMSK2 = (1 << 1); // enable interrupt
}

void init_int0() // initialize
{
	EICRA = 0b00000010; //  falling edge generates int0
	EIMSK = 0b00000001; // enable int0
}

ISR(ADC_vect) // reading pot
{
	adcval = ADC;
	ADCSRA |= (1 << ADSC);
}

ISR(INT0_vect) // pressing the button changes the mode
{
	nextMode();
}

ISR(TIMER2_COMPA_vect) // speed control
{
	switch (Mode)
	{
	case FanControl:
	{
		OCR0A = adcval / 4;
		break;
	}
	case LightControl:
	{
		OCR0B = adcval / 4;
		break;
	}
	}
}

int main()
{
	cli();

	initADC();
	i2c_master_init(I2C_SCL_FREQUENCY_100);
	disp = lq_init(0x27, 16, 2, LCD_5x8DOTS);
	init_timer0();
	init_timer2();

	DDRD |= (1 << 6) | (1 << 5); // PWM output pins as output;
	PORTD |= (1 << 2);			 // pull-up on PD2, button pulls to ground

	init_int0();
	Mode = FanControl;
	sei();

	lq_turnOnBacklight(&disp);

	while (1) // display and some logic
	{
		lq_setCursor(&disp, 0, 0);
		lq_print(&disp, "adsasd");
		sprintf(a, "%d", adcval);
		lq_print(&disp, a);

		_delay_ms(250);
	}
	return 0;
}