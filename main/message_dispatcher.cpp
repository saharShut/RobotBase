#include "message_dispatcher.h"
#include <malloc.h>
#include <string.h>


MessageDispatcher::MessageDispatcher()
{
	buffer_size = 0;
	current_index = 0;
}

bool MessageDispatcher::get(SerialFeedback* item)
{
	if(buffer_size > 0)
	{
		buffer_size--;
		current_index++;
		if(current_index >= BUFFER_SIZE)
		{
			current_index = 0;
		}
		memcpy(item, fifobuffer + current_index, sizeof(SerialFeedback));
//		*item = *(fifobuffer + current_index);
		return true;
	}
	return false;
}

bool MessageDispatcher::put(SerialFeedback* item)
{
	if(buffer_size >= BUFFER_SIZE)
	{
		return false;
	}
	unsigned int index_for_last_item;
	index_for_last_item = buffer_size + current_index + 1;
	if(index_for_last_item >= BUFFER_SIZE)
	{
		index_for_last_item  = index_for_last_item - BUFFER_SIZE;
	}
	memcpy(fifobuffer + current_index, item, sizeof(SerialFeedback));
	buffer_size++;
	return true;
}

MessageDispatcher::~MessageDispatcher()
{
	free((void*)fifobuffer);
}
