#include <avr/io.h>
#include <avr/interrupt.h>
#include <i2c_master.h>
#include <liquid_crystal_i2c.h>
#include <stdio.h>
#include <util/delay.h>

#define ADC_PIN 0
#define ADC_ZERO 20
#define ADC_MAX 1000

#define DELAYTIME 125

LiquidCrystalDevice_t disp;
char disp_text[2][17];

volatile uint16_t adcval  = 0;
volatile uint8_t fanspeed = 0;
volatile uint8_t lightval = 0;

uint16_t map(uint16_t x, uint16_t inLow, uint16_t inHigh, uint16_t outLow, uint16_t outHigh)
{
	return (uint32_t)(x - inLow) * (outHigh - outLow) / (inHigh - inLow) + outLow;
}
uint8_t adc_to_percent(uint16_t adc)
{
	return (uint8_t)map(adc, 0, 1023, 0, 100);
}

uint8_t adc_to_pwm(uint16_t adc, volatile uint8_t *percentage)
{
	uint8_t pwm = 0;
	if (adc > ADC_MAX)
	{
		pwm = 255;
		if (percentage != NULL)
		{
			*percentage = 100;
		}
		return pwm;
	}
	if (adc < ADC_ZERO)
	{
		pwm = 0;
		if (percentage != NULL)
		{
			*percentage = 0;
		}
		return pwm;
	}
	pwm = adc / 4;
	*percentage = adc_to_percent(adc);
	return pwm;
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

void initADC() // initializes adc, enables interrupt and starts reading from ADC_PIN
{
	ADMUX  = 0b01000000;
	ADCSRA = 0b10101111;
	ADCSRB = 0;

	ADMUX  |= (ADC_PIN & 0b00001111);
	ADCSRA |= (1 << 6);
}

void init_timer0() // initializes timer0 for phase correct pwm of duty cycle 0
{
	TCCR0A = 0b10100001; // pwm A, pwm B, wgm00 =1,  wgm01 = 0 (pahse correct pwm)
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
	EICRA = 0b00000010; // falling edge generates int0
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
		// OCR0B = adcval / 4;
		// fanspeed = adc_to_percent(adcval);
		OCR0B = adc_to_pwm(adcval, &fanspeed); 
		break;
	}
	case LightControl:
	{
		// OCR0A = adcval / 4;
		// lightval = adc_to_percent(adcval);
		OCR0A = adc_to_pwm(adcval, &lightval); 
		break;
	}
	}
}

int main()
{
	cli();

	i2c_master_init(I2C_SCL_FREQUENCY_100);
	// random library but worked well enough, sometimes the display just doesnt work and it needs a reupload
	disp = lq_init(0x27, 16, 2, LCD_5x8DOTS); 
	lq_turnOnBacklight(&disp);

	initADC();
	init_timer0(); // init pwm
	init_timer2(); // init timer interrupt
	init_int0();   // init button interrupt

	DDRD  |= (1 << 6) | (1 << 5); // PWM output pins as output;
	PORTD |= (1 << 2);			 // pull-up on PD2, button pulls to ground

	Mode = FanControl; // default mode

	sei();

	while (1) // display logic
	{
		//generate text
		sprintf(disp_text[0], "ADC %4u|SET %3s", adcval, (Mode == FanControl) ? "FAN" : "LED"); // i want to make this blink, TODO for later
		sprintf(disp_text[1], "FAN %3u%%|LED%3u%%", fanspeed, lightval);
		
		//display
		lq_setCursor(&disp, 0, 0);
		lq_print(&disp, disp_text[0]);
		lq_setCursor(&disp, 1, 0);
		lq_print(&disp, disp_text[1]);

		_delay_ms(DELAYTIME);
		
	}
	return 0;
}