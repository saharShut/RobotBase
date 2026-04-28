/*
 * controller_typec.h
 *
 *  Created on: 25 дек. 2025 г.
 *      Author: Alex
 */

#ifndef __CONTROLLER_TYPEC_H__
#define __CONTROLLER_TYPEC_H__


#include <cstdint>


typedef struct
{
    uint16_t  start;
    int16_t   steer;
    int16_t   speed;
    uint16_t  checksum;
} SerialCommand;

typedef struct
{
	uint16_t  start;
	int16_t   cmd1;
	int16_t   cmd2;
	int16_t   speedR_meas;
	int16_t   speedL_meas;
	int16_t   batVoltage;
	int16_t   boardTemp;
	uint16_t  cmdLed;
	uint16_t  checksum;
} SerialFeedback;


#endif /* MAIN_CONTROLLER_TYPEC_H_ */
