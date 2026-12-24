#include <avr/io.h>
#include <avr/interrupt.h>
#include <i2c_master.h>
#include <liquid_crystal_i2c.h>
#include <stdio.h>
#include <util/delay.h>

#define ADC_PIN 0

LiquidCrystalDevice_t disp;
char disp_text[2][17];

volatile uint16_t adcval = 69;
volatile uint8_t  fanspeed = 0;
volatile uint8_t  lightval = 0;

uint16_t map(uint16_t x, uint16_t inLow, uint16_t inHigh, uint16_t outLow, uint16_t outHigh){
	return (uint32_t)(x - inLow) * (outHigh - outLow) / (inHigh - inLow) + outLow;
}
uint8_t adc_to_percent(uint16_t adc){
	return (uint8_t) map(adc, 0, 1024, 0, 100);
}



volatile enum 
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
	OCR0A = 0;
	OCR0B = 0;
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
		fanspeed = adc_to_percent(adcval);
		break;
	}
	case LightControl:
	{
		OCR0B = adcval / 4;
		lightval = adc_to_percent(adcval);
		break;
	}
	}
}

int main()
{
	cli();

	i2c_master_init(I2C_SCL_FREQUENCY_100);
	disp = lq_init(0x27, 16, 2, LCD_5x8DOTS);
	lq_turnOnBacklight(&disp);

	initADC();
	init_timer0(); // init pwm
	init_timer2(); // init timer interrupt
	init_int0();   // init button interrupt

	DDRD  |= (1 << 6) | (1 << 5); // PWM output pins as output;
	PORTD |= (1 << 2);			  // pull-up on PD2, button pulls to ground

	Mode = FanControl;

	sei();

	
	while (1) // display and some logic
	{
		//lq_clear(&disp);
		lq_setCursor(&disp, 0, 0);
		sprintf(disp_text[0], "ADC %4u|SET %3s", adcval, (Mode == FanControl)  ? "FAN" : "LED");
		sprintf(disp_text[1], "FAN %3u%%LED %3u%%", fanspeed, lightval);
		lq_print(&disp, disp_text[0]);
		lq_setCursor(&disp, 1, 0);
		lq_print(&disp, disp_text[1]);
		
		_delay_ms(250);
	}
	return 0;
}