#include <stdio.h>
#include <stdbool.h>
#include <unistd.h>
#include <inttypes.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "driver/uart.h"
//#include "sdkconfig.h"
#include "controller_types.h"
#include "esp_task_wdt.h"
#include "message_dispatcher.h"

#include "RF24.h"


#define PIN_NUM_MISO 12
#define PIN_NUM_MOSI 13
#define PIN_NUM_CLK  14
#define PIN_NUM_CS   15

#define PIN_NUM_CE   27


#define ECHO_TEST_TXD (17)
#define ECHO_TEST_RXD (16)
#define ECHO_UART_PORT_NUM 2

static const char *TAG = "UART TEST";
const uint8_t noiseAddress[][2] = { { 0x55, 0x55 }, { 0xAA, 0xAA }, { 0xA0, 0xAA }, { 0xAB, 0xAA }, { 0xAC, 0xAA }, { 0xAD, 0xAA } };
MessageDispatcher* messanger;


bool checkBuffer(uint8_t* data)
{
	SerialFeedback* feedback = (SerialFeedback*)data;
	if(feedback->start != 0xabcd)
	{
		return false;
	}
	uint16_t crc_summ = 0;
	crc_summ = feedback->start ^ feedback->speedR_meas ^ feedback->speedL_meas ^
			feedback->cmdLed ^ feedback->cmd2 ^ feedback->cmd1 ^ feedback->boardTemp ^
			feedback->batVoltage;
	if(crc_summ != feedback->checksum)
	{
		return false;
	}
	return true;
}


void printFeedback(SerialFeedback* sf)
{
	printf("Speed L: %x\n", sf->speedL_meas);
	printf("Speed R: %x\n", sf->speedR_meas);
	printf("Bat Voltage: %x\n", sf->batVoltage);
}

static void command_send_task(void *arg)
{
	SerialCommand command =
	{
		.start = 0xABCD,
		.steer = 0,
		.speed = 0,
		.checksum = 0xABCD
	};
	while(1)
	{
		uart_write_bytes(ECHO_UART_PORT_NUM, (void*)&command, sizeof(SerialCommand));
//		printf("Send command\n");
		vTaskDelay(10 / portTICK_PERIOD_MS);
	}
}

static void echo_task(void *arg)
{


    // Configure a temporary buffer for the incoming data
    uint8_t *data = (uint8_t *) malloc(sizeof(SerialFeedback));
    uint8_t length = 0; //

    while (1) {
        // Read data from the UART
        int len = uart_read_bytes(ECHO_UART_PORT_NUM, data + length, sizeof(SerialFeedback) - length, 20 / portTICK_PERIOD_MS);
        // Write data back to the UART
        // uart_write_bytes(ECHO_UART_PORT_NUM, (const char *) data, len);
        if (len) {
            // new bytes was readed
            // printf("UART TEST: Recv bytes: ");
            uint8_t* input_stream = data;
            length = length + len;

            int offset = 0; // offset in buffer where start symbol start
            if(length > 1) // find start symbol
            {
            	for(int i = 0; i < length - 1; i++)
            	{
            		uint16_t* byte = (uint16_t*)(input_stream + i);
            		if(*byte == 0xabcd)
            		{
            			offset = i;
            			break;
            		}
            	}
            	if(offset)
            	{
            		// need to shift buffer
            		for(int y = 0; y < length - offset; y++)
            		{
            			*(data + y) = *(data + y + offset);
            		}
            		length = length - offset;
            	}
            	if(length == sizeof(SerialFeedback))
            	{
            		if(checkBuffer(data)) // need check buffer for correct information
            		{
//            			printFeedback((SerialFeedback*)data);
            			// in buffer valid data
            			messanger->put((SerialFeedback*)data);
            			length = 0;
            		}
            		else
            		{
            			int _offset = 0;
            			// crc not correct. May be we found not start packet
            			for(int i = 0; i < length; i++)
            			{
            				if(*input_stream == 0xcd)
            				{
            					_offset = i;
            					break;
            				}
            			}
            			if(_offset)
            			{
            				// need to shift buffer
            				for(int y = 0; y < length - _offset; y++)
            				{
            					*(data + y) = *(data + y + _offset);
            				}
            				length = length - _offset;
            			}
            			else
            			{
            				length = 0;
            			}
            		}
            	}

            }
        }
    }
}

// Used to control whether this node is sending or receiving
bool role = false;  // true = TX node, false = RX node
uint8_t address[][6] = { "1Node", "2Node" };

const uint8_t num_channels = 128;
uint8_t values[num_channels];

uint8_t data;

#define SIZE 32

extern "C" void app_main(void)
{
	esp_err_t ret;

	messanger = new MessageDispatcher();

	if(messanger == nullptr)
	{
		printf("Can`t allocate messanger\n");
		while(1)
		{
			;
		}
	}

    /* Configure parameters of an UART driver,
     * communication pins and install the driver */
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    int intr_alloc_flags = 0;

#if CONFIG_UART_ISR_IN_IRAM
    intr_alloc_flags = ESP_INTR_FLAG_IRAM;
#endif

    ESP_ERROR_CHECK(uart_driver_install(ECHO_UART_PORT_NUM, 256, 0, 0, NULL, intr_alloc_flags));
    ESP_ERROR_CHECK(uart_param_config(ECHO_UART_PORT_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(ECHO_UART_PORT_NUM, ECHO_TEST_TXD, ECHO_TEST_RXD, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

	RF24 radio = RF24((rf24_gpio_pin_t)PIN_NUM_CE, (rf24_gpio_pin_t)PIN_NUM_CS);

	// initialize the transceiver on the SPI bus
	if (!radio.begin()) {
	    printf("radio hardware is not responding!!\n");
	}
	else
	{
		printf("\n\nOK!!!\n\n");
	}

	xTaskCreate(echo_task, "uart_echo_task", 2048, NULL, 10, NULL);
	xTaskCreate(command_send_task, "command_send_task", 2048, NULL, 10, NULL);

	sleep(2);

	radio.setDataRate(RF24_1MBPS);
	radio.setCRCLength(RF24_CRC_8);
	radio.setPALevel(RF24_PA_MIN);
	radio.setChannel(0x6f);
	radio.setPayloadSize(18);
	radio.setAutoAck(true);
	radio.powerUp();
	radio.stopListening();
	radio.openWritingPipe(1234);
	radio.printPrettyDetails(); // (larger) function that prints human readable data

	while(true)
	{
		SerialFeedback packet;
		if(messanger->get(&packet))
		{
			radio.write((void*)&packet, sizeof(packet));
			printf("Data: ");
			for(int i = 0; i < 18; i++)
			{
				printf("%2X ", *((uint8_t*)&packet) + i);
			}
			printf("Write data %d length\n", sizeof(packet));

		}
		//		delay(100);
	}

}
