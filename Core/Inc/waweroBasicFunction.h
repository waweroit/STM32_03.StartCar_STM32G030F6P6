/*
 * waweroBasicFunction.h
 *
 *  Created on: october 27, 2024
 *      Author: wawer
 */
#pragma once
#ifndef INC_WAWEROBASICFUNCTION_H_
#define INC_WAWEROBASICFUNCTION_H_
#include "main.h"

typedef struct LoRa_setting LoRa;

extern TIM_HandleTypeDef htim14;

int InitializeMyLoRa(LoRa *myLoRadev);
//ralated to  delayUS ------------------------------------------------- START
void DelayInit(void);
void DelayUS(uint32_t us);

#endif /* INC_WAWEROBASICFUNCTION_H_ */
