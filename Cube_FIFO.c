// Cube_FIFO.c
// Runs on any Cortex microcontroller
// Provide functions that initialize a FIFO, put data in, get data out,
// and return the current size.
// Team Epsilon, 4/30/26

/* This example accompanies the book
   "Embedded Systems: Real Time Interfacing to ARM Cortex M Microcontrollers",
   ISBN: 978-1463590154, Jonathan Valvano, copyright (c) 2015
   Programs 3.7, 3.8., 3.9 and 3.10 in Section 3.7

 Copyright 2015 by Jonathan W. Valvano, valvano@mail.utexas.edu
    You may use, edit, run or distribute this file
    as long as the above copyright notice remains
 THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
 OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
 MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
 VALVANO SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL,
 OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
 For more information about my classes, my research, and my books, see
 http://users.ece.utexas.edu/~valvano/
 */

#include <stdbool.h>
#include <stdint.h>

#include "Cube_FIFO.h"
#include "os.h"

// Two-pointer implementation of the receive FIFO
// can hold 0 to RXFIFOSIZE-1 elements

cubeDataType volatile *CubePutPt; // put next
cubeDataType volatile *CubeGetPt; // get next
cubeDataType static CubeFifo[CUBEFIFOSIZE];
Sema4Type CubeFifoAvailable;

// initialize pointer FIFO
void CubeFifo_Init(void)
{
	long sr;
	sr = StartCritical(); // make atomic
	OS_InitSemaphore(&CubeFifoAvailable, 0);
	CubePutPt = CubeGetPt = &CubeFifo[0]; // Empty
	EndCritical(sr);
}
// add element to end of pointer FIFO
// return RXFIFOSUCCESS if successful
int CubeFifo_Put(cubeDataType *data)
{
	cubeDataType volatile *nextPutPt;
	nextPutPt = CubePutPt + 1;
	if (nextPutPt == &CubeFifo[CUBEFIFOSIZE]) {
		nextPutPt = &CubeFifo[0]; // wrap
	}
	if (nextPutPt == CubeGetPt) {
		return (CUBEFIFOFAIL); // Failed, fifo full
	} else {
		CubePutPt->row = data->row;
		CubePutPt->col = data->col;
		CubePutPt = nextPutPt; // Success, update
		OS_Signal(&CubeFifoAvailable);
		return (CUBEFIFOSUCCESS);
	}
}
// remove element from front of pointer FIFO
// return RXFIFOSUCCESS if successful
int CubeFifo_Get(cubeDataType *datapt)
{
	OS_Wait(&CubeFifoAvailable);
	// Empty
	*datapt = *(CubeGetPt++);
	if (CubeGetPt == &CubeFifo[CUBEFIFOSIZE]) {
		CubeGetPt = &CubeFifo[0]; // wrap
	}
	return (CUBEFIFOSUCCESS);
}
// check element from back of pointer FIFO
// return RXFIFOSUCCESS if successful
int CubeFifo_Front(cubeDataType *datapt)
{
	// OS_Wait(&CubeFifoAvailable);
	if (CubeGetPt == CubeFifo && CubeGetPt == CubeFifo) {
		return CUBEFIFOFAIL;
	}
	datapt->col = CubeGetPt->col;
	datapt->row = CubeGetPt->row;
	return CUBEFIFOSUCCESS;
	// OS_Signal(&CubeFifoAvailable); // Did not consume
}
// check element from back of pointer FIFO
// return RXFIFOSUCCESS if successful
int CubeFifo_Back(cubeDataType *datapt)
{
	// OS_Wait(&CubeFifoAvailable);
	if (CubeGetPt == CubeFifo && CubeGetPt == CubeFifo) {
		return CUBEFIFOFAIL;
	}
	datapt->col = CubePutPt->col;
	datapt->row = CubePutPt->row;
	return CUBEFIFOSUCCESS;
	// OS_Signal(&CubeFifoAvailable); // Did not consume
}
// number of elements in pointer FIFO
// 0 to RXFIFOSIZE-1
uint32_t CubeFifo_Size(void)
{
	if (CubePutPt < CubeGetPt) {
		return ((uint32_t)(CubePutPt - CubeGetPt +
				   (CUBEFIFOSIZE * sizeof(cubeDataType))) /
			sizeof(cubeDataType));
	}
	return ((uint32_t)(CubePutPt - CubeGetPt) / sizeof(cubeDataType));
}

bool CubeFifo_Equals(const cubeDataType *a, const cubeDataType *b)
{
	return (a->col == b->col && a->row == b->row);
}
