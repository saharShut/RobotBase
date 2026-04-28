/*
 * message_dispatcher.h
 *
 *  Created on: 23 апр. 2026 г.
 *      Author: Alex
 */

#ifndef MESSAGE_DISPATCHER_H_
#define MESSAGE_DISPATCHER_H_

#include "controller_types.h"

constexpr unsigned int BUFFER_SIZE = 16;


class MessageDispatcher
{
public:
	MessageDispatcher();

	bool put(SerialFeedback* item);

	bool get(SerialFeedback* item);

	~MessageDispatcher();
private:

	SerialFeedback fifobuffer[BUFFER_SIZE];
	unsigned int current_index; // pointed to first item in buffer
	unsigned int buffer_size;
};




#endif /* MESSAGE_DISPATCHER_H_ */
