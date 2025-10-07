#ifndef stm32f10x_h
#include "stm32f10x.h"
#endif

#ifndef stdlib_h
#include "stdlib.h"
#endif

#define R volatile const
#define RW volatile
#define W volatile
	
#define LOW 0
#define HIGH 1

#define gpio_clock_base (uint8_t) 2    //gpio clock bits start from 2nd bit

void pinMode(RW GPIO_TypeDef*, RW uint8_t, RW uint8_t, RW int8_t);
void digitalWrite(RW GPIO_TypeDef*, RW uint8_t, RW uint8_t);
uint8_t digitalRead(RW GPIO_TypeDef*, RW uint8_t);
void setPin(RW GPIO_TypeDef*, RW uint8_t);
void clearPin(RW GPIO_TypeDef*, RW uint8_t);

void SysTick_Handler(void);

enum GPIO_MODES { INPUT, OUTPUT_10MHZ, OUTPUT_2MHZ, OUTPUT_50MHZ };   //gpio modes
enum INPUT_CNF { ANALOG, FLOATING, PULL_UP =  2, PULL_DOWN = -2 };     //input configuration
enum OUTPUT_CNF { PUSH_PULL, OPEN_DRAIN, ALTERNATE_PUSH_PULL, ALTERNATE_OPEN_DRAIN };  //output configuration

//can size of the params of these func can be reduced? (just like bit fields of struct) 
//only 2-3 bits are required for every params (gpioMode, modeConfig, output etc.)
void pinMode(RW GPIO_TypeDef* gpioPort, RW uint8_t pin, RW uint8_t gpioMode, RW int8_t mode_config) {
	if(pin > 15) return;
	
//	RW uint32_t * registers[] = { & gpioPort->CRL, & gpioPort->CRH };
//	int index = (pin & 8) % 7;       //0 or 1
//	RW uint32_t * config_reg = registers[index];
	
	//enabling respective clock for gpio in rcc_apb2enr
	RW uint8_t rcc_bit_pos = (uint8_t) ( ( ( (uint32_t) gpioPort) - GPIOA_BASE ) / 0x400 );
	rcc_bit_pos += gpio_clock_base;
	RCC->APB2ENR |= (1 << rcc_bit_pos);
	while( !( RCC->APB2ENR & (1<<rcc_bit_pos) ));    //always wait for peripheral clock to be anable as modifying the peripheral without clock may generate bus fault
	
	//selecting one register from CRL and CRH
	RW uint32_t * config_reg = (RW uint32_t *) ( (pin < 8) ? (& gpioPort->CRL) : (& gpioPort->CRH) );
	
	//pin %= 8;                    //to map 8-15 to 0 to 7 (CRH register), 0-7 would be 0-7 (CRL)
	RW uint8_t bits_pos = (pin % 8) * 4;     //maps to the starting of mode and cnf bits of the given pin
	
	*config_reg &= ~ ( (0x0Fu) << bits_pos);     //clearing all the bits of the given pin's config register
	
	*config_reg |= (uint32_t) ( gpioMode << bits_pos );         //mode bits of the pin
	*config_reg |= (uint32_t) ( abs(mode_config) << (bits_pos + 2) );    //cnf bits of the pin, abs as enum PULL_DOWN is -2
	
	if(gpioMode != INPUT) return;          //if input, check for pull up or down
	
	if(mode_config == PULL_DOWN) {
		clearPin(gpioPort, pin);        //for input pull-down
		return;
	}
	else if(mode_config == PULL_UP) setPin(gpioPort, pin);      //for input pull-up
}

//if  interrupt occurs between one of the instructions inside this function, then maybe ODR register may not have expected value
void digitalWrite(RW GPIO_TypeDef* gpioPort, RW uint8_t pin, RW uint8_t output) {
	if(pin > 15) return;
	gpioPort->ODR &= ~(1u << pin);        //clearing the output pin
	gpioPort->ODR |= (uint32_t) (output << pin);    //low or high on the pin
	//above both the statements are rmw sequences (read, modify and write)
}

//setPin and clear pin are the atomic functions (will modify ODR register in one APB2 cycle)
//BSRR and BRR are atomic registers (no need to disable interrupts while modifying these registers)
void setPin(RW GPIO_TypeDef* gpioPort, RW uint8_t pin) {
	if(pin > 15) return;
	gpioPort->BSRR =  (1u << pin);       //set the pin, others remain unchanged
}

void clearPin(RW GPIO_TypeDef* gpioPort, RW uint8_t pin) {
	if(pin > 15) return;
	gpioPort->BRR =  (1u << pin);       //clear the pin, others remain unchanged	
}

uint8_t digitalRead(RW GPIO_TypeDef* gpioPort, RW uint8_t pin) {
	if(pin > 15) return 0;
//	if( gpioPort->IDR & (1u << pin) ) return 1;        //if non-zero, that pin would be HIGH
//	return 0;           //otherwise low
	return (gpioPort->IDR >> pin) & 0x01;
}

