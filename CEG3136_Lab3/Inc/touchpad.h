#ifndef TOUCHPAD_H_
#define TOUCHPAD_H_

#include <stdint.h>
#include <stdbool.h>
#include "display.h"

// Single press on the Touchpad
typedef enum { NONE=-1, MIN=0, N0=0, N1=2, N2=3, N3=4, N4=5, N5=6,
               N6=7, N7=8, N8=9, N9=9, SHIFT=10, NEXT=11, MAX=11 } Press_t;

// Numeric entry value
typedef uint32_t Entry_t;

void TouchEnable(void);                            // Initialize touch sensor
Press_t TouchInput(Page_t page);                   // Get single pad press
bool TouchEntry(Page_t page, Entry_t *num);        // Ongoing numeric entry

void ScanTouchpad(void);                           // Housekeeping: Check for Touchpad input
void ClearTouchpad(void);                          // Discard input buffer

#endif /* TOUCHPAD_H_ */
