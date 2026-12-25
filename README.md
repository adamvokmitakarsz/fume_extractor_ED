# FUME EXTRACTOR

This is a quick project for my electronics class for some extra marks.

The criteria were to:

* Build something on avr
* Program on registers
* Try to touch on everything that was mentioned in the labs

So I built a simple fume extractor and light for soldering based on an Arduino Nano clone. Atleast the control part, currently its only on a breadboard and has no chassis, but its enough for the demo.

## How it works

* Plug it in and it's on
* You set the fan speed or light intensity with the potentiometer
* Pressing the button toggles between setting the fan speed and light intensity
* A 1602 I2C Display shows the current status.

https://github.com/user-attachments/assets/1d7e221e-a1a0-449e-af34-cb8d33c90a0c

## Notes and limitations

* This project was written in AVR C using PlatformIO. I tried to do things simply and logically.
* The 12V regulator is fed off of the 5V output of the Nano, meaning that the system has a tendency to brownout, especially when quickly increasing its speed.
* I want to add a tachometer-fan, so the motor starting current can be provided
* The I2C display library I used is seemingly not too reliable, with the display sometimes just not working. My hardware could definitely be at fault aswell.
