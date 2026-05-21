// Alarm system app
#include <stdio.h>
#include "alarm.h"
#include "systick.h"
#include "gpio.h"
#include <stdbool.h>


// GPIO pins

static const Pin_t BlueLED = {GPIOB, 7};   // Pin PB7  -> User LD2
static const Pin_t RedLED = {GPIOA, 9};   // Pin PA9 -> User LD1
static const Pin_t GreenLED = {GPIOC, 7};   // Pin PC7  -> User LD3
static const Pin_t MotionSensor = {GPIOB, 9};   // Pin PB9  -> User MS1
static const Pin_t Button = {GPIOB, 2};   // Pin PB2  -> User E-Stop1
static const Pin_t Buzzer = {GPIOA, 0};   // Pin PA)  -> User Buzzer




static enum {DISARMED, ARMED, TRIGGERED} state;

// Constants
// ...
#define BLINK_PERIOD 1000   // 1 second for Green and Blue LED
#define DISARM_TIME 3000  // 3 seconds or more to disarm
#define ARM_TIME 2000   // Less than 2 seconds to arm

// Variables
// ...

static Time_t pressTime = 0; // time button is pressed
static Time_t pressDur = 0; // how button pressed
static bool pressed = false; // if button is pressed
static Time_t lastToggle;   // time for LEDs
static bool greenOn = true; // if green is on]
static bool motion = false; // motion detection flag
static bool buttonHeld = false; // if button is held

// Declare interrupt callback functions
static void CallbackMotionDetect();
static void CallbackButtonPress();
static void CallbackButtonRelease();



// Initialization code
void Init_Alarm (void) {
 // ...
	GPIO_Enable(BlueLED);
	GPIO_Mode(BlueLED, OUTPUT);
	GPIO_Output(BlueLED, LOW);

	GPIO_Enable(RedLED);
	GPIO_Mode(RedLED, OUTPUT);
	GPIO_Output(RedLED, LOW);

	GPIO_Enable(GreenLED);
	GPIO_Mode(GreenLED, OUTPUT);
	GPIO_Output(GreenLED, LOW);

	GPIO_Enable(Button);
	GPIO_Mode(Button, INPUT);

	GPIO_Enable(MotionSensor);
	GPIO_Mode(MotionSensor, INPUT);

	GPIO_Enable(Buzzer);
	GPIO_Mode(Buzzer, OUTPUT);
	GPIO_Output(Buzzer, LOW);


	GPIO_Callback(MotionSensor, CallbackMotionDetect, RISE);
	GPIO_Callback(Button, CallbackButtonPress, RISE);
	GPIO_Callback(Button, CallbackButtonRelease, FALL);

	StartSysTick();
	lastToggle = TimeNow();

	state = DISARMED;
}
// Task code (state machine)
void Task_Alarm (void) {
 switch (state) {

 case DISARMED:
 // ...
	 GPIO_Output(RedLED, LOW);
	 GPIO_Output(BlueLED, LOW);
	 GPIO_Output(GreenLED, LOW);
	 GPIO_Output(Buzzer, LOW);



	 if(pressed){
		 if (pressed && pressDur <= ARM_TIME) {
			 state = ARMED;
			 printf("... at time %u", TimeNow());
			 pressed = false;
			 pressDur = 0;
		 }
	 }

	 pressed = false;
	 pressDur = 0;

	 break;

 case ARMED:
 // ...
	 GPIO_Output(Buzzer, LOW);

	if (TimePassed(lastToggle) >= BLINK_PERIOD) {

		  GPIO_Output(RedLED, LOW);


		if (greenOn) {
		  GPIO_Output(GreenLED, LOW);
		  GPIO_Output(BlueLED, HIGH);
		} else {
		  GPIO_Output(BlueLED, LOW);
		  GPIO_Output(GreenLED, HIGH);
		}

		greenOn = !greenOn;
		lastToggle = TimeNow();
	}


	if (buttonHeld && TimePassed(pressTime) >= DISARM_TIME){
			 state = DISARMED;
			 printf("DISARMED at time %u\n", TimeNow());
			 pressed = false;
			 buttonHeld = false;
			 pressDur = 0;
		 }

	if (motion){
		state = TRIGGERED;
		motion = false;
	}

	pressed = false;
	pressDur = 0;
	break;


 case TRIGGERED:
 // ...
	 GPIO_Output(RedLED, HIGH);
	 GPIO_Output(BlueLED, LOW);
	 GPIO_Output(GreenLED, LOW);
	 GPIO_Output(Buzzer, HIGH);


	 if(pressed){
		 if (pressDur <= ARM_TIME) {
		 			 state = ARMED;
		 			 printf("... at time %u", TimeNow());
		 			 pressed = false;
		 			 pressDur = 0;
		 			 buttonHeld = false;
		 		 }
		 }

	 if (buttonHeld && TimePassed(pressTime) >= DISARM_TIME){
		 state = DISARMED;
		 printf("DISARMED at time %u\n", TimeNow());
		 pressed = false;
		 pressDur = 0;
		 buttonHeld = false;

	 }
	 pressed = false;
	 pressDur = 0;

	 break;
 }
}


void CallbackMotionDetect (void) {
 // ...
	motion = true; // flag

}
void CallbackButtonPress (void) {
 // ...
	pressTime = TimeNow();
	buttonHeld = true;   // mark that it's being held

}
void CallbackButtonRelease (void) {
 // ...
	pressDur = TimePassed(pressTime);

	if (pressDur >= 50) {
	        pressed = true;
	        buttonHeld = false;
	}

}



