// Calculator app
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "calc.h"
#include "display.h"
#include "touchpad.h"
#define NMAX 10 // Maximum number of operands
static Press_t operation; // Selected operation
static Entry_t operand[NMAX]; // Numeric operands
static int count; // Count of operands received
static int arrLen = 0;
static int displayIndex = 0;

static Entry_t result; // Calculation result
static enum {MENU, PROMPT, ENTRY,OP_SEL, RUN, SHOW, WAIT} state;


//Parameters

uint32_t CalcBasic(uint32_t op, uint32_t a, uint32_t b);
uint32_t CalcGCD(uint32_t a, uint32_t b);
uint32_t CalcFactorial(uint32_t n);
uint32_t CalcFibonacci(uint32_t n);
void     CalcSort(uint32_t *arr, uint32_t len);
uint32_t CalcAverage(uint32_t *arr, uint32_t len);


// Initialization
void Init_Calc (void) {
	 DisplayEnable();
	 TouchEnable();
}
// Runtime
void Task_Calc (void) {

	switch (state) {

	 case MENU:
	 // Prepare for a new operation
		 operation = NONE;
		 arrLen = 0;
	 for (int i = 0; i < NMAX; i++)
		 operand[i] = 0;
		 count = 0;
		 result = 0;

		 // Show operations
		 DisplayPrint(CALC, 0, "1:4F 2:GCD 3:!");
		 DisplayPrint(CALC, 1, "4:Fib 5:Srt 6: Av");
		 state = PROMPT;
		break;

	 case PROMPT:
		 if (operation == NONE)
		 operation = TouchInput(CALC);
		 switch ((int)operation) {

	 case 1: // 4F
		 if (count==2)
			 state = OP_SEL;
		 else{
		        DisplayPrint(CALC, 0, "Enter num %d:", count + 1);
		        state = ENTRY;
		    }
		    break;
	 case 2: // GCD
		 if (count ==2)
			 state = RUN;
		    else {
		        DisplayPrint(CALC, 0, "Enter num %d:", count + 1);
		        state = ENTRY;
		    }
		    break;
	 case 3: // Factorial
	 case 4: // Fibonacci
	     if (count == 1)
	         state = RUN;
	     else {
	         DisplayPrint(CALC, 0, "Enter n:");
	         state = ENTRY;
	     }
	     break;
	 case 5: // Sort
	 case 6: // Average
	     if (arrLen == 0) {
	         DisplayPrint(CALC, 0, "Enter array size:");
	         state = ENTRY;          // Reuse ENTRY to read length
	     }
	     else if (count == arrLen) { // done entering all numbers
	         state = RUN;
	     }
	     else {
	         DisplayPrint(CALC, 0, "Enter num %d:", count + 1);
	         state = ENTRY;
	     }
	     break;

//	 if (count == 1)
//	 state = RUN;
//	 else {
//	 DisplayPrint(CALC, 0, "Enter a number:");
//	 state = ENTRY;
//	 }
//	 break;
		default:
			break;// Do nothing
		}
		break;




		 case ENTRY: {
		        bool done = TouchEntry(CALC, &operand[count]);
		        DisplayPrint(CALC, 1, "%u", operand[count]);

		        // Only move on when input is finished
		        if (!done) {
		            break;   // stay in ENTRY until user finishes entering the number
		        }

		        // If we're entering array size (for Sort or Average)
		        if ((operation == 5 || operation == 6) && arrLen == 0) {
		            arrLen = operand[count];       // store size
		            if (arrLen > 10) arrLen = 10;  // safety limit

		            operand[count] = 0;
		            count = 0;                     // reset count for array items

		            DisplayPrint(CALC, 1, "");
		            DisplayPrint(CALC, 0, "Enter num 1:");
		            DisplayPrint(CALC, 1, "");
		            state = ENTRY;                 // stay in ENTRY to enter first array element
		        }
		        else {
		            // Normal operand entry
		            count++;
		            state = PROMPT;                // go back to PROMPT to decide what to do next
		        }

		        break;
		    }




	 case OP_SEL:
	     DisplayPrint(CALC, 0, "1:Add 2:Sub");
	     DisplayPrint(CALC, 1, "3:Mul 4:Div");

	     {
	         Press_t opChoice = TouchInput(CALC);
	         if (opChoice >= 1 && opChoice <= 4) {
	             result = CalcBasic(opChoice, operand[0], operand[1]);
	             state = SHOW;
	         }
	     }
	     break;

	 case RUN:
	 DisplayPrint(CALC, 0, "Calculating...");
	 DisplayPrint(CALC, 1, "");
	 state = SHOW;

     switch ((int)operation) {
     case 1: // 4-function
         // Example: 1=add, 2=sub, 3=mul, 4=div
         result = CalcBasic(1, operand[0], operand[1]);  // just pick one op for now
         break;

     case 2:
         result = CalcGCD(operand[0], operand[1]);
         break;

     case 3:
         result = CalcFactorial(operand[0]);
         break;

     case 4:
         result = CalcFibonacci(operand[0]);
         break;

     case 5:
         CalcSort(operand, arrLen);
         displayIndex = 0;
         state = SHOW;

         break;

     case 6:
         result = CalcAverage(operand, arrLen);

         break;


	 default:
		 break;
	 }
	 break;

     case SHOW:
         if (operation == 5) {      // Sort → display one element at a time
             DisplayPrint(CALC, 0, "Element %d:", displayIndex + 1);
             DisplayPrint(CALC, 1, "%u", operand[displayIndex]);
         }
         else {
             DisplayPrint(CALC, 0, "Result:");

             if (operation == 6) {   // Average → print x.y
                 uint32_t whole   = result / 10;
                 uint32_t decimal = result % 10;
                 DisplayPrint(CALC, 1, "%u.%u", whole, decimal);
             }
             else {
                 DisplayPrint(CALC, 1, "%u", result);
             }
         }

         state = WAIT;
         break;


     case WAIT:
         if (TouchInput(CALC) != NONE) {

             // For Sort: step through each element
             if (operation == 5 && displayIndex < arrLen - 1) {
                 displayIndex++;
                 state = SHOW;  // show next element
             }
             else {
                 state = MENU;  // otherwise return to menu
             }
         }
         break;
	}

}

