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
#include "CAN_DISPLAY.h"
#include "DISPLAY.h"

#define RADAR_ID 0x120          // RADAR DATA: DISTL, DISTH, STATUS

// Set up the clock, the UART0 debug console, CAN0, the buttons and the LED.
void init(void)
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

    CAN_Init();
    LED_Init();
	
		SSI_Init();
		LCD_Reset();
	
		LCD_Command(0X01);  delayMs(150);   // software reset
		LCD_Command(0X11);  delayMs(150);   // sleep out
		LCD_Command(0X29);                  // display on

    // Enable processor interrupts.
    ROM_IntMasterEnable();
}

int main(void)
{
    uint32_t tx_done_seen = 0;  // tx_done_count the last time we checked
    uint32_t error_seen = CAN_STATUS_LEC_NONE;  // bus_error last time
    uint32_t error;
    uint32_t blue_timer = 0;    // ticks left in the blue "received" flash
    tCANMsgObject frame;        // a received frame...
    uint8_t data[8];            // ...and its data bytes
    uint32_t i;

    init();     

    UARTprintf("\ncan_simple_example started :)\n");
    UARTprintf("Set the adapter to classical CAN, %d bit/s.\n", CAN_BIT_RATE);

    while(1)
    {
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

        }

        // Update the LED: a blue "received" flash shows first; otherwise red
        // while there is a CAN error, green once our frames are being
        // acknowledged, or off if nothing has been sent yet.
        if(blue_timer > 0)
        {
            blue_timer--;
            LED_Show(LED_BLUE);
        }
        else if(error_seen != CAN_STATUS_LEC_NONE)
        {
            LED_Show(LED_RED);
        }
        else if(tx_done_seen > 0)
        {
            LED_Show(LED_GREEN);
        }
        else
        {
            LED_Show(LED_OFF);
        }

        // Check the buttons every 10 ms.  A button's contacts bounce for a few
        // ms when pressed or released; checking less often than that keeps
        // one press from looking like several.
    }
}



