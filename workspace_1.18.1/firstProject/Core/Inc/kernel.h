#ifndef INC_KERNEL_H_
#define INC_KERNEL_H_
#include "main.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define SHPR2 *(uint32_t*)0xE000ED1C //for setting SVC priority, bits 31-24
#define SHPR3 *(uint32_t*)0xE000ED20 // PendSV is bits 23-16
#define _ICSR *(uint32_t*)0xE000ED04 //This lets us trigger PendSV
#define STACK_SIZE  0x400
#define STACK_POOL_SIZE  0x4000
#define ROUND_ROBIN_TIMEOUT 5

uint32_t* allocateNewStack();
bool osCreateThread(void* function_pointer, void* thread_input);
bool osCreateThreadWithDeadline(void* function_pointer, void* thread_input, uint32_t round_robin_timeout);
void osKernelInitialize();
void osKernelStart();
void SVC_Handler_Main(unsigned int *svc_args);
void osSched();
void osYield(void);


typedef struct k_thread{
uint32_t* sp; //stack pointer
void (*thread_function)(void*); //function pointer
uint32_t timeslice;
uint32_t runtime;
}thread;

#endif /* INC_KERNEL_H_ */
