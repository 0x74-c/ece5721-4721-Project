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
#include "DISPLAY_UI.h"

#define RADAR_ID 0x002          // RADAR DATA        //KRISTIAN SINISHTAJ

#define THRESHOLD 3             // RADAR NOISE       //KRISTIAN SINISHTAJ


// Set up the clock, the UART0 debug console, CAN0, the buttons and the LED.   //PULLED FROM CAN DEMO TO GET UART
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
	

    init();           // CAN INIT                      //KRISTIAN SINISHTAJ

		SSI_Init();       // DISPLAY INIT                  //KRISTIAN SINISHTAJ
	
		Display_Init();   // AI DISPLAY INIT               //KRISTIAN SINISHTAJ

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
	
		uint8_t STATUSL = 0;      // STATUS OF LEFT RADAR                  //KRISTIAN SINISHTAJ HAD LEFT SENSOR TAJWARE HAD RIGHT
		uint8_t DISTLL = 0;       // LOWER BITS OF LEFT RADAR
		uint8_t DISTHL = 0;       // HIGHER BITS LEFT RADAR
		uint8_t STATUSR = 0;      // STATUS OF RIGHT RADAR
		uint8_t DISTLR = 0;       // LOWER BITS OF RIGHT RADAR
		uint8_t DISTHR = 0;       // HIGHER BITS OF RIGHT RADAR
		uint16_t DISTL = 0;       // TOTAL DISTANCE LEFT
		uint16_t DISTR = 0;       // TOTAL DISTANCE RIGHT 
		uint16_t LASTDISTL = 0;   // PREVIOUS DISTANCE
		uint16_t LASTDISTR = 0;   // PREVIOUS DISTANCE
		uint8_t CNCL = 0;         // COLOR NOT CHANGING   1-RED 0-GREEN
		uint8_t CNCR = 0;         // COLOR NOT CHANGING   1-RED 0-GREEN

    init1();                  //UART OTHER INITS
 
	
    //UARTprintf("\ncan_simple_example started :)\n");
    //UARTprintf("Set the adapter to classical CAN, %d bit/s.\n", CAN_BIT_RATE);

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
////////////////////////////////////////RECIEVING CAN FRAMES AND GETTING RADAR DATA////////////////////////  //KRISTIAN SINISHTAJ
        // A frame arrived   
   if(CAN_Receive(&frame, data))
        {
	   if(frame.ui32MsgID == RADAR_ID && frame.ui32MsgLen >= 6){
								STATUSL = data[0];
								DISTLL  = data[1]; 
							  DISTHL  = data[2];
							  STATUSR = data[3];
								DISTLR  = data[4];
								DISTHR  = data[5];
								DISTL = DISTLL | (DISTHL << 8);  //COMBINATION OF HIGH BYTES AND LOW BYTES
								DISTR = DISTLR | (DISTHR << 8);  //COMBINATION OF HIGH BYTES AND LOW BYTES
							  //UARTprintf("(STATUSL) : %d\r\n", STATUSL);
								//UARTprintf("(DISTL) : %d\r\n", DISTL);
								//UARTprintf("(STATUSR) : %d\r\n", STATUSR);
								//UARTprintf("(DISTR) : %d\r\n", DISTR);
								//UARTprintf("\r\n");
							
				//---RADAR PARSING CODE---//    STATUS / 0 = NO TARGET / 1 = MOVING TARGET / 2 = STATIONARY TARGET  ////KRISTIAN SINISHTAJ
				// LEFT RADAR
				if(STATUSL == 0){       //NO TARGET
					Display_UpdateLeft("CLEAR", DISTL, "--");  // AI - X1,Y1,Z1 
					if(CNCL == 1){                             //ONLY UPDATE THE COLOR IF ITS DIFFERENT
						Display_SetBoxAlert(DISPLAY_LEFT, 0);      // AI - 1 = RED / 0 = GREEN
						CNCL = 0;
					}		
					LASTDISTL = 0;
				}
				else {                                      // SOMETHING IS IN THE FIELD
					if (LASTDISTL == 0) {                     // FIRST READING SINCE TARGET APPEARED
						LASTDISTL = DISTL;
						Display_UpdateLeft("OBJECT", DISTL, "--");  // AI - X1,Y1,Z1       
						if(CNCL == 0){
									Display_SetBoxAlert(DISPLAY_LEFT, 1);      // AI - 1 = RED / 0 = GREEN
									CNCL = 1;
								}		    
					}
					else {
						int diffL = (int)DISTL - (int)LASTDISTL;   // + = FURTHER, - = CLOSER

						if (STATUSL == 1) {                 // MOVING TARGET
							if (diffL < -THRESHOLD) {         // DISTANCE SHRANK
								Display_UpdateLeft("Object", DISTL, "NEARING");  // AI - X1,Y1,Z1
								if(CNCL == 0){
									Display_SetBoxAlert(DISPLAY_LEFT, 1);      // AI - 1 = RED / 0 = GREEN
									CNCL = 1;
								}								
                LASTDISTL = DISTL;
							}
							else if (diffL > THRESHOLD) {     // DISTANCE GREW
								Display_UpdateLeft("Object", DISTL, "LEAVING");  // AI - X1,Y1,Z1       
								if(CNCL == 0){
									Display_SetBoxAlert(DISPLAY_LEFT, 1);      // AI - 1 = RED / 0 = GREEN
									CNCL = 1;
								}		
							}
							else {                            // SMALL CHANGE = NOISE            
							}
						}
						else if (STATUSL == 2) {             // STATIONARY TARGET
							Display_UpdateLeft("OBJECT", DISTL, "FIXED");  // AI - X1,Y1,Z1       
							if(CNCL == 0){
									Display_SetBoxAlert(DISPLAY_LEFT, 1);      // AI - 1 = RED / 0 = GREEN
									CNCL = 1;
								}		
							LASTDISTL = DISTL;            
						}
					}
				}
				

				// RIGHT RADAR
				if(STATUSR == 0){       //NO TARGET
					Display_UpdateRight("CLEAR", DISTR, "--");  // AI - X1,Y1,Z1 
					if(CNCR == 1){
						Display_SetBoxAlert(DISPLAY_RIGHT, 0);      // AI - 1 = RED / 0 = GREEN
						CNCR = 0;
					}		
					LASTDISTR = 0;
				}
				else {                                      // SOMETHING IS IN THE FIELD
					if (LASTDISTR == 0) {                     // FIRST READING SINCE TARGET APPEARED
						LASTDISTR = DISTR;
						Display_UpdateRight("OBJECT", DISTR, "--");  // AI - X1,Y1,Z1       
						if(CNCR == 0){
									Display_SetBoxAlert(DISPLAY_RIGHT, 1);      // AI - 1 = RED / 0 = GREEN
									CNCR = 1;
								}		    
					}
					else {
						int diffR = (int)DISTR - (int)LASTDISTR;   // + = FURTHER, - = CLOSER

						if (STATUSR == 1) {                 // MOVING TARGET
							if (diffR < -THRESHOLD) {         // DISTANCE SHRANK
								Display_UpdateRight("Object", DISTR, "NEARING");  // AI - X1,Y1,Z1
								if(CNCR == 0){
									Display_SetBoxAlert(DISPLAY_RIGHT, 1);      // AI - 1 = RED / 0 = GREEN
									CNCR = 1;
								}								
                LASTDISTL = DISTR;
							}
							else if (diffR > THRESHOLD) {     // DISTANCE GREW
								Display_UpdateLeft("Object", DISTR, "LEAVING");  // AI - X1,Y1,Z1       
								if(CNCR == 0){
									Display_SetBoxAlert(DISPLAY_RIGHT, 1);      // AI - 1 = RED / 0 = GREEN
									CNCR = 1;
								}		
							}
							else {                            // SMALL CHANGE = NOISE            
							}
						}
						else if (STATUSR == 2) {             // STATIONARY TARGET
							Display_UpdateRight("OBJECT", DISTR, "FIXED");  // AI - X1,Y1,Z1       
							if(CNCR == 0){
									Display_SetBoxAlert(DISPLAY_RIGHT, 1);      // AI - 1 = RED / 0 = GREEN
									CNCR = 1;
							}		
							LASTDISTR = DISTR;            
						}
					}
				}	
			}
		}
	}
}
