// Main.c
// Runs on LM4F120/TM4C123
// You may use, edit, run or distribute this file
// You are free to change the syntax/organization of this file

// Jonathan W. Valvano 2/20/17, valvano@mail.utexas.edu
// Modified by Sile Shu 10/4/17, ss5de@virginia.edu
// Modified by Mustafa Hotaki 7/29/18, mkh3cf@virginia.edu
// Created Team Epsilon 4/20/2026

#include <stdint.h>
#include "OS.h"
#include "tm4c123gh6pm.h"
#include "LCD.h"
#include <string.h>
#include "UART.h"
#include "FIFO.h"
#include "joystick.h"
#include "PORTE.h"
#include "config.h"
#include "game.h"
#include "rand.h"
#include "utils.h"

#if defined(DEBUG)
#include <stdio.h>
#endif

// Constants
#define BGCOLOR LCD_BLACK
#define PERIOD 4000000 // DAS 20Hz sampling period in system time units
#define PSEUDOPERIOD 8000000
#define LIFETIME 1000
#define RUNLENGTH 600 // 30 seconds run length

extern Sema4Type LCDFree;
uint16_t origin
	[2]; // The original ADC value of x,y if the joystick is not touched, used as reference
int16_t x = 63; // horizontal position of the crosshair, initially 63
int16_t y = 63; // vertical position of the crosshair, initially 63
int16_t prevx, prevy; // Previous x and y values of the crosshair
uint8_t select; // joystick push
uint8_t area[2];
uint32_t PseudoCount;

unsigned long NumCreated; // Number of foreground threads created
unsigned long NumSamples; // Incremented every ADC sample, in Producer
unsigned long UpdateWork; // Incremented every update on position values
unsigned long Calculation; // Incremented every cube number calculation
unsigned long
	DisplayCount; // Incremented every time the Display thread prints on LCD
unsigned long
	ConsumerCount; // Incremented every time the Consumer thread prints on LCD
unsigned long
	Button1RespTime; // Latency for Task 2 = Time between button1 push and response on LCD
unsigned long
	Button2RespTime; // Latency for Task 7 = Time between button2 push and response on LCD
unsigned long Button1PushTime; // Time stamp for when button 1 was pushed
unsigned long Button2PushTime; // Time stamp for when button 2 was pushed

//---------------------User debugging-----------------------
unsigned long DataLost; // data sent by Producer, but not received by Consumer
long MaxJitter; // largest time jitter between interrupts in usec
#define JITTERSIZE 64
unsigned long const JitterSize = JITTERSIZE;
unsigned long JitterHistogram[JITTERSIZE] = {
	0,
};
unsigned long TotalWithI1;
unsigned short MaxWithI1;

/**
 * A periodic task to update crosshair to match the current joystick input
 */
void pthread_crosshair_update(void)
{
	uint16_t raw_x, raw_y;
	float raw_dx, raw_dy;
	uint8_t select;
	jsDataType data;

	// Read analog values
	BSP_Joystick_Input(&raw_x, &raw_y, &select);

	// Scale to [-1, +1]
	raw_dx = (float)(raw_x - origin[0]) / 2048.0;
	raw_dy = (float)(raw_y - origin[1]) / 2048.0;

	// Non-linear map
	raw_dx = utils_cubic_gain(raw_dx);
	raw_dy = utils_cubic_gain(raw_dy);

	// Scale by SENSITIVITY as utils_cubic_gain's range is [-1, 1] which is too small
	x = utils_clip(x + JOYSTICK_SENSITIVITY * raw_dx, CROSSHAIR_XMIN,
		       CROSSHAIR_XMAX);
	y = utils_clip(y - JOYSTICK_SENSITIVITY * raw_dy, CROSSHAIR_YMIN,
		       CROSSHAIR_YMAX);

	data.x = x;
	data.y = y;

	JsFifo_Put(data);
}

//------------------Task 2--------------------------------
// background thread executes with SW1 button
// one foreground task created with button push
// foreground treads run for 2 sec and die
// ***********ButtonWork*************
void ButtonWork(void)
{
	uint32_t StartTime, CurrentTime, ElapsedTime;
	StartTime = OS_MsTime();
	ElapsedTime = 0;
	OS_bWait(&LCDFree);
	Button1RespTime = OS_MsTime() - Button1PushTime; // LCD Response here
	BSP_LCD_FillScreen(BGCOLOR);
	//Button1FuncTime = OS_MsTime() - Button1PushTime;
	//Button1PushTime = 0;
	while (ElapsedTime < LIFETIME) {
		CurrentTime = OS_MsTime();
		ElapsedTime = CurrentTime - StartTime;
		BSP_LCD_Message(0, 5, 0, "Life Time:", LIFETIME);
		BSP_LCD_Message(1, 0, 0, "Horizontal Area:", area[0]);
		BSP_LCD_Message(1, 1, 0, "Vertical Area:", area[1]);
		BSP_LCD_Message(1, 2, 0, "Elapsed Time:", ElapsedTime);
		OS_Sleep(50);
	}
	BSP_LCD_FillScreen(BGCOLOR);
	OS_bSignal(&LCDFree);
	OS_Kill(); // done, OS does not return from a Kill
}

//************SW1Push*************
// Called when SW1 Button pushed
// Adds another foreground task
// background threads execute once and return
void SW1Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		if (OS_AddThread(&ButtonWork, 128, 4)) {
			OS_ClearMsTime();
			NumCreated++;
		}
		OS_ClearMsTime(); // at least 20ms between touches
		Button1PushTime = OS_MsTime(); // Time stamp
	}
}

//--------------end of Task 2-----------------------------

//------------------Task 3--------------------------------

//******** Consumer ***************
// foreground thread, accepts data from producer
// Display crosshair and its positions
// inputs:  none
// outputs: none
void Consumer(void)
{
	while (NumSamples < RUNLENGTH) {
		jsDataType data;
		JsFifo_Get(&data);
		OS_bWait(&LCDFree);

		BSP_LCD_DrawCrosshair(prevx, prevy,
				      LCD_BLACK); // Draw a black crosshair
		BSP_LCD_DrawCrosshair(data.x, data.y,
				      LCD_RED); // Draw a red crosshair

		BSP_LCD_Message(1, 5, 3, "X: ", x);
		BSP_LCD_Message(1, 5, 12, "Y: ", y);
		ConsumerCount++;
		OS_bSignal(&LCDFree);
		prevx = data.x;
		prevy = data.y;
		//OS_Suspend();
	}
	OS_Kill(); // done
}

//--------------end of Task 3-----------------------------

//------------------Task 4--------------------------------
// foreground thread that runs without waiting or sleeping
// it executes some calculation related to the position of crosshair
//******** CubeNumCalc ***************
// foreground thread, calculates the virtual cube number for the crosshair
// never blocks, never sleeps, never dies
// inputs:  none
// outputs: none

void CubeNumCalc(void)
{
	uint16_t CurrentX, CurrentY;
	while (1) {
		if (NumSamples < RUNLENGTH) {
			CurrentX = x;
			CurrentY = y;
			area[0] = CurrentX / 22;
			area[1] = CurrentY / 20;
			Calculation++;
			//OS_Suspend();
		}
	}
}
//--------------end of Task 4-----------------------------

//------------------Task 5--------------------------------
// UART background ISR performs serial input/output
// Two software fifos are used to pass I/O data to foreground
// The interpreter runs as a foreground thread
// inputs:  none
// outputs: none

void Interpreter(void)
{
	char command[80];
	while (1) {
		UART_OutCRLF();
		UART_OutString(">>");
		UART_InString(command, 79);
		UART_OutCRLF();
		if (!(strcmp(command, "NumSamples"))) {
			UART_OutString("NumSamples: ");
			UART_OutUDec(NumSamples);
		} else if (!(strcmp(command, "NumCreated"))) {
			UART_OutString("NumCreated: ");
			UART_OutUDec(NumCreated);
		} else if (!(strcmp(command, "MaxJitter"))) {
			UART_OutString("MaxJitter: ");
			UART_OutUDec(MaxJitter);
		} else if (!(strcmp(command, "DataLost"))) {
			UART_OutString("DataLost: ");
			UART_OutUDec(DataLost);
		} else if (!(strcmp(command, "UpdateWork"))) {
			UART_OutString("UpdateWork: ");
			UART_OutUDec(UpdateWork);
		} else if (!(strcmp(command, "Calculations"))) {
			UART_OutString("Calculations: ");
			UART_OutUDec(Calculation);
		} else if (!(strcmp(command, "FifoSize"))) {
			UART_OutString("JSFifoSize: ");
			UART_OutUDec(JSFIFOSIZE);
		} else if (!(strcmp(command, "Display"))) {
			UART_OutString("DisplayWork: ");
			UART_OutUDec(DisplayCount);
		} else if (!(strcmp(command, "Consumer"))) {
			UART_OutString("ConsumerWork: ");
			UART_OutUDec(ConsumerCount);
		} else {
			UART_OutString("Command incorrect!");
		}
		//OS_Suspend();
	}
}
//--------------end of Task 5-----------------------------

//------------------Task 6--------------------------------

//************ PeriodicUpdater ***************
// background thread, do some pseudo works to test if you can add multiple periodic threads
// inputs:  none
// outputs: none
void PeriodicUpdater(void)
{
	PseudoCount++;
}

//************ Display ***************
// foreground thread, do some pseudo works to test if you can add multiple periodic threads
// inputs:  none
// outputs: none
void Display(void)
{
	while (NumSamples < RUNLENGTH) {
		OS_bWait(&LCDFree);
		BSP_LCD_Message(1, 4, 0, "PseudoCount: ", PseudoCount);
		DisplayCount++;
		OS_bSignal(&LCDFree);
		//OS_Sleep(1);
		OS_Suspend();
	}
	OS_Kill(); // done
}

//--------------end of Task 6-----------------------------

//------------------Task 7--------------------------------
// background thread executes with button2
// one foreground task created with button push
// ***********ButtonWork2*************
void Restart(void)
{
	uint32_t StartTime, CurrentTime, ElapsedTime;
	NumSamples = RUNLENGTH; // first kill the foreground threads
	OS_Sleep(50); // wait
	StartTime = OS_MsTime();
	ElapsedTime = 0;
	OS_bWait(&LCDFree);
	Button2RespTime = OS_MsTime() - Button2PushTime; // Response on LCD here
	BSP_LCD_FillScreen(BGCOLOR);
	while (ElapsedTime < 500) {
		CurrentTime = OS_MsTime();
		ElapsedTime = CurrentTime - StartTime;
		BSP_LCD_DrawString(5, 6, "Restarting", LCD_WHITE);
	}
	BSP_LCD_FillScreen(BGCOLOR);
	OS_bSignal(&LCDFree);
	// restart
	DataLost = 0; // lost data between producer and consumer
	NumSamples = 0;
	UpdateWork = 0;
	MaxJitter = 0; // in 1us units
	PseudoCount = 0;
	x = 63;
	y = 63;
	NumCreated += OS_AddThread(&Consumer, 128, 1);
	NumCreated += OS_AddThread(&Display, 128, 3);
	OS_Kill(); // done, OS does not return from a Kill
}

//************SW2Push*************
// Called when Button2 pushed
// Adds another foreground task
// background threads execute once and return
void SW2Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		if (OS_AddThread(&Restart, 128, 4)) {
			OS_ClearMsTime();
			NumCreated++;
		}
		OS_ClearMsTime(); // at least 20ms between touches
		Button2PushTime = OS_MsTime(); // Time stamp
	}
}

//--------------end of Task 7-----------------------------

// Fill the screen with the background color
// Grab initial joystick position to bu used as a reference
void CrossHair_Init(void)
{
	BSP_LCD_FillScreen(BGCOLOR);
	BSP_Joystick_Input(&origin[0], &origin[1], &select);
}

// Initialize the random seed from some source of entropy
void Random_Init(void)
{
	Random_Set_Seed(OS_Time());
}

//******************* Main Function**********
#if WHICH_MAIN == gameMain
int main(void)
{
	OS_Init(); // initialize, disable interrupts
	UART_Init();
	BSP_LCD_OutputInit();
	BSP_Joystick_Init();
	Random_Init();
	JsFifo_Init();

	BSP_LCD_FillScreen(BGCOLOR);
	BSP_Joystick_Input(&origin[0], &origin[1], &select);

#if defined(DEBUG)
	char buffer[19];
	snprintf(buffer, sizeof(buffer), "Origin %4d,%4d\r\n", origin[0],
		 origin[1]);
	UART_OutCRLF();
	UART_OutString(buffer);
#endif

	DataLost = 0; // lost data between producer and consumer
	NumSamples = 0;
	MaxJitter = 0; // in 1us units
	PseudoCount = 0;

	//*******attach background tasks***********
	OS_AddSW1Task(&SW1Push, 4);
	OS_AddSW2Task(&SW2Push, 4);
	OS_AddPeriodicThread(&pthread_crosshair_update, PERIOD,
			     3); // 2 kHz real time sampling of PD3
	OS_AddPeriodicThread(&PeriodicUpdater, PSEUDOPERIOD, 3);

	NumCreated = 0;
	// create initial foreground threads
	NumCreated += OS_AddThread(&Interpreter, 128, 2);
	NumCreated += OS_AddThread(&Consumer, 128, 1);
	NumCreated += OS_AddThread(&CubeNumCalc, 128, 3);
	NumCreated += OS_AddThread(&Display, 128, 3);

	OS_Launch(TIME_2MS); // doesn't return, interrupts enabled in here
	return 0; // this never executes
}
#endif
