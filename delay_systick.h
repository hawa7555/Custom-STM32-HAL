#ifndef stm32f10x_h
#include "stm32f10x.h"
#endif

#ifndef stdlib_h
#include "stdlib.h"
#endif
#include "gpio_func.h"

void delay_ms(uint32_t);
uint32_t get_PCLK2(void);

volatile static int wait = 1;

void delay_ms(uint32_t value_ms)
{
	SysTick->CTRL &= ~(1u<<0);         //systick disable
	
//	SysTick->CTRL &= ~(1u<<2);        //9 MHz clock
//	SysTick->LOAD = 9000-1 ;
//	SysTick->VAL = 9000-1 ;
	
	SystemCoreClockUpdate();          //updating the SystemCoreClock variable
	
	SysTick->CTRL |= (1<<2);        //SystemCoreClock 
	SysTick->LOAD = (SystemCoreClock/1000)-1;
	SysTick->VAL = (SystemCoreClock/1000)-1;
	
	//__NVIC_EnableIRQ(SysTick_IRQn);
	NVIC_EnableIRQ(SysTick_IRQn);
	SysTick->CTRL |= (1<<1);        //systick interrupt enable
	
	SysTick->CTRL |= (1<<0);          //systick enable
	for(uint32_t i = 0; i<value_ms; i++) {
		//while( !( SysTick->CTRL & (1<<16) ) );
		while(wait);
		wait = 1;
	}
	SysTick->CTRL &= ~(1u<<0);         //systick disable
}

void SysTick_Handler(void) {
	NVIC_ClearPendingIRQ(SysTick_IRQn);      //clear request from NVIC
	wait = 0;
}

uint32_t get_PCLK2()                            //get apb2 peripheral clock
{
	SystemCoreClockUpdate();
	volatile uint8_t apb_presc = (RCC->CFGR >> 11) & 0x07;
	volatile uint32_t pclk2 = apb_presc < 4 ? SystemCoreClock : SystemCoreClock / (uint8_t) (double) pow(2, apb_presc-3);
	return pclk2;
}