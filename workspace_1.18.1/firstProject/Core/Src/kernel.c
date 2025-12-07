#include "kernel.h"
#include "main.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define STACK_SIZE  0x400
#define STACK_POOL_SIZE  0x4000
#define ROUND_ROBIN_TIMEOUT 5

uint32_t* stackptr;
uint32_t* MSP_INIT_VAL;
uint32_t current_stack;

thread threads[STACK_POOL_SIZE/STACK_SIZE];
uint32_t threads_created = 0;
uint32_t current_thread_index = 0;

uint32_t* allocateNewStack() {

    uint32_t* pointer;
    if((uint32_t*)current_stack > MSP_INIT_VAL - (STACK_POOL_SIZE - STACK_SIZE)){
        current_stack = current_stack - STACK_SIZE;
        pointer = (uint32_t*)current_stack;
    }
    else{
        pointer = NULL;
    }
    return pointer;
}
bool osCreateThread(void* function_pointer, void* thread_input) {
	stackptr = (uint32_t*)allocateNewStack();
	if(stackptr == NULL)
		return false;

	*(--stackptr) = 1<<24; //A magic number, this is xPSR
	*(--stackptr) = (uint32_t)function_pointer; //the function name
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=(uint32_t)thread_input;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;
	*(--stackptr)=0xA;

	   threads[threads_created].sp = stackptr;
	   threads[threads_created].thread_function = function_pointer;
	   threads[threads_created].timeslice = ROUND_ROBIN_TIMEOUT;
	   threads[threads_created].runtime = ROUND_ROBIN_TIMEOUT;

	   threads_created++;
	return true;
}

bool osCreateThreadWithDeadline(void* function_pointer, void* thread_input, uint32_t round_robin_timeout) {
	stackptr = (uint32_t*)allocateNewStack();
		if(stackptr == NULL)
			return false;

		*(--stackptr) = 1<<24; //A magic number, this is xPSR
		*(--stackptr) = (uint32_t)function_pointer; //the function name
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=(uint32_t)thread_input;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;
		*(--stackptr)=0xA;

		   threads[threads_created].sp = stackptr;
		   threads[threads_created].thread_function = function_pointer;
		   threads[threads_created].timeslice = round_robin_timeout;
		   threads[threads_created].runtime = round_robin_timeout;

		   threads_created++;
		return true;
}

void osKernelInitialize() {
	MSP_INIT_VAL = *(uint32_t**)0x0;
	current_stack = MSP_INIT_VAL;

	//set the priority of PendSV to almost the weakest
	SHPR3 |= 0xFE << 16; //shift the constant 0xFE 16 bits to set PendSV priority
	SHPR2 |= 0xFDU << 24; //Set the priority of SVC higher than PendSV
}

void osKernelStart() {
	__asm("SVC #3");
}

void SVC_Handler_Main(unsigned int *svc_args)
{
	extern void runFirstThread(void);
	unsigned int svc_number;
	/*
	 * Stack contains:
	 * r0, r1, r2, r3, r12, r14, the return address and xPSR
	 * First argument (r0) is svc_args[0]
	 */
	svc_number = ( ( char * )svc_args[ 6 ] )[ -2 ] ;
	switch( svc_number )
	{
		case 17: //17 is sort of arbitrarily chosen
			printf("Success!\r\n");
			break;
		case 0:
			printf("Warning\r\n");
			break;
		case 1:
			printf("ERROR\r\n");
			break;
		case 3:
			__set_PSP(threads[current_thread_index].sp);
			runFirstThread();
			break;
		case 14:
			//Pend an interrupt to do the context switch
			_ICSR |= 1<<28;
			__asm("isb");
			break;
		default: /* unknown SVC */
			break;
	}
}

	void osSched()
	{
		threads[current_thread_index].sp = (uint32_t*)(__get_PSP() - 8*4);
		current_thread_index = (current_thread_index+1)%threads_created;
		__set_PSP(threads[current_thread_index].sp);


		return;
	}

	void osYield(void){
		__asm("SVC #14");

	}




