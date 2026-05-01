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

// initialize pointer FIFO
void CubeFifo_Init(CubeFifo *fifo)
{
	long sr;
	sr = StartCritical(); // make atomic
	OS_InitSemaphore(&(fifo->lock), 0);
	fifo->put_ptr = fifo->get_ptr = &fifo->container[0]; // Empty
	EndCritical(sr);
}

// add element to end of pointer FIFO
// return RXFIFOSUCCESS if successful
int CubeFifo_Put(CubeFifo *fifo, cubeDataType *data)
{
	cubeDataType *next_put_ptr;
	next_put_ptr = fifo->put_ptr + 1;
	if (next_put_ptr == &(fifo->container[CUBEFIFOSIZE])) {
		next_put_ptr = fifo->container;
	}
	if (next_put_ptr == fifo->get_ptr) {
		return (CUBEFIFOFAIL); // Failed, fifo full
	} else {
		fifo->put_ptr->row = data->row;
		fifo->put_ptr->col = data->col;
		fifo->put_ptr = next_put_ptr; // Success, update
		OS_bSignal(&fifo->lock);
		return (CUBEFIFOSUCCESS);
	}
}

// remove element from front of pointer FIFO
// return RXFIFOSUCCESS if successful
int CubeFifo_Get(CubeFifo *fifo, cubeDataType *datapt)
{
	OS_bWait(&fifo->lock);
	// Empty
	// *datapt = *(fifo->get_ptr++);
	datapt->row = fifo->get_ptr->row;
	datapt->col = fifo->get_ptr->col;
	fifo->get_ptr++;
	if (fifo->get_ptr == &(fifo->container[CUBEFIFOSIZE])) {
		fifo->get_ptr = &fifo->container[0]; // wrap
	}
	return (CUBEFIFOSUCCESS);
}
// check element from back of pointer FIFO
// return RXFIFOSUCCESS if successful
int CubeFifo_Front(CubeFifo *fifo, cubeDataType *datapt)
{
	if (fifo->get_ptr == fifo->container &&
	    fifo->put_ptr == fifo->container) {
		return CUBEFIFOFAIL;
	}
	datapt->col = fifo->get_ptr->col;
	datapt->row = fifo->get_ptr->row;
	return CUBEFIFOSUCCESS;
}
// check element from back of pointer FIFO
// return RXFIFOSUCCESS if successful
int CubeFifo_Back(CubeFifo *fifo, cubeDataType *datapt)
{
	// OS_Wait(&CubeFifoAvailable);
	if (fifo->get_ptr == fifo->container &&
	    fifo->put_ptr == fifo->container) {
		return CUBEFIFOFAIL;
	}
	datapt->col = fifo->put_ptr->col;
	datapt->row = fifo->put_ptr->row;
	return CUBEFIFOSUCCESS;
}
// number of elements in pointer FIFO
// 0 to RXFIFOSIZE-1
uint32_t CubeFifo_Size(CubeFifo *fifo)
{
	if (fifo->put_ptr < fifo->get_ptr) {
		return (fifo->put_ptr - fifo->get_ptr +
			sizeof(fifo->container)) /
		       sizeof(cubeDataType);
	}
	return ((uint32_t)(fifo->put_ptr - fifo->get_ptr) /
		sizeof(cubeDataType));
}

bool CubeDataType_Equals(const cubeDataType *a, const cubeDataType *b)
{
	return (a->col == b->col && a->row == b->row);
}
