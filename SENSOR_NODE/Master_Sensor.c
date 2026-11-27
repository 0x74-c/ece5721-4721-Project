
#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/can.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "utils/uartstdio.h"
#include "RADAR.h"
#include "can_sensor.h"

#define RADAR_ID 0x002          // RADAR DATA ID

// Set up the clock, the UART0 debug console, CAN0, the buttons and the LED.
void init1(void)
{
    // Run directly from the 16 MHz crystal.
    ROM_SysCtlClockSet(SYSCTL_SYSDIV_1 | SYSCTL_USE_OSC | SYSCTL_OSC_MAIN |
                       SYSCTL_XTAL_16MHZ);

    // Debug console: UART0 on GPIO A0/A1, 115,200 8-N-1, used by UARTprintf().
    ROM_SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    ROM_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    ROM_GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    UARTStdioConfig(0, 115200, ROM_SysCtlClockGet());
	

    RADAR_init();                 //RADAR INIT
		

		init();                       //CAN INIT

    // Enable processor interrupts.
    ROM_IntMasterEnable();
}

int main(void)
{

    uint32_t tx_done_seen = 0;  // tx_done_count the last time we checked
    uint32_t error_seen = CAN_STATUS_LEC_NONE;  // bus_error last time
    uint32_t error;
    tCANMsgObject frame;        // a received frame...
    uint8_t data[8];            // ...and its data bytes
    uint32_t i;
		uint8_t RADAR_DATA[3];      // THE RADAR FRAME WE SEND: DISTL, DISTLH, STATUS
	
    init1();     

	
    UARTprintf("\ncan_simple_example started :)\n");
    UARTprintf("Set the adapter to classical CAN, %d bit/s.\n", CAN_BIT_RATE);

    while(1)
    {
				if(RADAR_read()){
						RADAR_DATA[0] = (uint8_t)STATUS; 
						RADAR_DATA[1] = (uint8_t)DISTL; 
						RADAR_DATA[2] = (uint8_t)DISTH; 
						CAN_Send(RADAR, RADAR_ID, RADAR_DATA, 3);
			
        // A sent frame was acknowledged.
        if(tx_done_count != tx_done_seen)
        {
            tx_done_seen = tx_done_count;
            UARTprintf("  acknowledged (%u so far)\n", tx_done_seen);
        }

        // The error state changed: show it on the debug console.
        error = bus_error;
        if(error != error_seen)
        {
            error_seen = error;
            if(error == CAN_STATUS_LEC_NONE)
            {
                UARTprintf("CAN bus OK\n");
            }
            else
            {
                UARTprintf("CAN error: %s\n", CAN_ErrorName(error));
            }
        }

        // A frame arrived: show it and flash blue.
        if(CAN_Receive(&frame, data))
        {
            // The controller holds only one received frame; if another
            // arrived before we read this one, the older one was lost.
            if(frame.ui32Flags & MSG_OBJ_DATA_LOST)
            {
                UARTprintf("(frames lost: they came faster than we read them)\n");
            }

            if(frame.ui32Flags & MSG_OBJ_EXTENDED_ID)
            {
                UARTprintf("Received ID 0x%08x:", frame.ui32MsgID);
            }
            else
            {
                UARTprintf("Received ID 0x%03x:", frame.ui32MsgID);
            }
            for(i = 0; i < frame.ui32MsgLen && i < 8; i++)
            {
                UARTprintf(" %02x", data[i]);
            }
            UARTprintf("\n");

        

        // RADAR FRAME: data[0] = STATUS, data[1] = DISTL, data[2] = DISTH
            if(frame.ui32MsgID == RADAR_ID && frame.ui32MsgLen >= 3)
            {
                UARTprintf("   -> distance: %u cm  status: %u",
                           data[0] | (data[1] << 8), data[2]);
            }
            UARTprintf("\n");
					}
				}
			}
}