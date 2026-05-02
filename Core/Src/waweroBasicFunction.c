/*
 * waweroBasicFunction.c
 *
 *  Created on: Feb 4, 2024
 *      Author: wawer
 */

#include "waweroBasicFunction.h"
#include "spi.h"

//ralated to  LoRa ------------------------------------------------- START

int InitializeMyLoRa(LoRa *myLoRadev)
{

	*myLoRadev = newLoRa();

	myLoRadev->CS_port         = NSS_GPIO_Port;
	myLoRadev->CS_pin          = NSS_Pin;
	myLoRadev->reset_port      = RST_GPIO_Port;
	myLoRadev->reset_pin       = RST_Pin;
	myLoRadev->DIO0_port       = DIO0_EXTI_GPIO_Port;
	myLoRadev->DIO0_pin        = DIO0_EXTI_Pin;
	myLoRadev->hSPIx           = &hspi1;

	myLoRadev->frequency       = 457;							  // default = 433 MHz
	myLoRadev->spredingFactor  = SF_7;							// default = SF_7
	myLoRadev->bandWidth		 = BW_125KHz;				  // default = BW_125KHz
	myLoRadev->crcRate         = CR_4_5;						// default = CR_4_5
	myLoRadev->power	         = POWER_20db;				// default = 20db
	myLoRadev->overCurrentProtection = 100; 							// default = 100 mA
	myLoRadev->preamble	     = 10;		  					// default = 8;


	LoRa_reset(myLoRadev);
	int ret = LoRa_init(myLoRadev);
	if(ret== LORA_OK)
	{
		return LORA_OK;
	}
	else
		return ret ;
}


//ralated to  delayUS ------------------------------------------------- START
void DelayInit(void)
{
    HAL_TIM_Base_Start(&htim14);
}

void DelayUS(uint32_t us) {
    __HAL_TIM_SET_COUNTER(&htim14, 0);  // reset licznika

    while (__HAL_TIM_GET_COUNTER(&htim14) < us);  // czekaj
}

//ralated to  delayUS ------------------------------------------------- END
