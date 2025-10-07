#ifndef stm32f10x_h
#include "stm32f10x.h"
#endif

#ifndef stdlib_h
#include "stdlib.h"
#endif
#ifndef stdio_h
#include "stdio.h"
#endif
#include "gpio_func.h"
#include "delay_systick.h"
#include "math.h"

#include <stdarg.h>

#define LOGS_ENABLE   uart1_init(115200)
#define LOG_PRINT(str,...) myPrint(str, __VA_ARGS__)

void uart1_init(uint32_t);
void uart1_send(char);
char uart1_read(void);
void uart1_sendString(char*);
uint32_t get_PCLK2(void);
void USART1_IRQHandler(void);
void myPrint(char*,...);

uint32_t get_PCLK2()                            //get apb2 peripheral clock
{
	SystemCoreClockUpdate();
	volatile uint8_t apb_presc = (RCC->CFGR >> 11) & 0x07;
	volatile uint32_t pclk2 = apb_presc < 4 ? SystemCoreClock : SystemCoreClock / (uint8_t) (double) pow(2, apb_presc-3);
	return pclk2;
}

void uart1_init(uint32_t baudRate)
{
	pinMode(GPIOA, 9, OUTPUT_50MHZ, ALTERNATE_PUSH_PULL);       //PA9 Tx1
	pinMode(GPIOA, 10, INPUT, FLOATING);                        //PA10 Rx1
	RCC->APB2ENR |= (RCC_APB2ENR_AFIOEN) | (RCC_APB2ENR_USART1EN);
	
	USART1->CR1 &= ~(USART_CR1_M);                                    //8bit data
	USART1->CR2 &= ~(USART_CR2_STOP_0 | USART_CR2_STOP_1);           //1 stop bit
	
	volatile double uart_div = (double) ( (double) (get_PCLK2() / 16) / baudRate);
	
	volatile double uart_fraction = (double) ( 16 * (double) (uart_div - (uint16_t) uart_div) );
	volatile uint8_t nearest_decimal = (uint8_t) ( uart_fraction + (uart_fraction - (uint8_t) uart_fraction ) );          //nearest decimal rounded off (> 0.5 to next decimal)
	
	//nearest_decimal max value is 16, so carry is added to mantissa
	volatile uint16_t uart_mantissa = (uint16_t) uart_div + (nearest_decimal == 16);
	
	//taking 12 bits for mantissa, (& 0x0fff) doesn't change the reserved bits, 4 bits for fraction 
	USART1->BRR = 0x00;
	USART1->BRR |= ( (uart_mantissa & 0x0FFF) << 4) | (nearest_decimal & 0x0F);
  
	USART1->CR1 |= (USART_CR1_TE) | (USART_CR1_RE) | (USART_CR1_UE);  //tx,rx, usart enable
}

void uart1_send(char data)
{
	while(! (USART1->SR & USART_SR_TXE) );  //wait for TXE to 1
	USART1->DR = data;
}

char uart1_read()
{
	while(! (USART1->SR & USART_SR_RXNE) );  //wait for RXEN to 1
	return (char) USART1->DR;
}

void uart1_sendString(char* data)
{
	while(*data != '\0')
	{
		uart1_send(*data++);
		//delay_ms(1000);
	}
}

void USART1_IRQHandler()
{
	NVIC_ClearPendingIRQ(USART1_IRQn);
	if( USART1->SR & (USART_SR_RXNE) ) {              //receive interrupt
		uart1_send( (char) USART1->DR);
	}
}

void myPrint(char* format,...) {
	char buffer[100];
	va_list args;
	va_start(args, format);
	vsprintf(buffer, format, args);
	//printf("%s", buffer);
	uart1_sendString(buffer);
	va_end(args);
}

