#ifndef CAN_SENSOR_H
#define CAN_SENSOR_H

#include <stdint.h>
#include <stdbool.h>
#include "driverlib/can.h"


#define CAN_BIT_RATE 500000     // for messages only; CAN_Init() sets the timing

#define RADAR          1        // message object that SENDS THE RADAR   //WE
#define RX_OBJECT      2        // message object that RECIEVES 

void CAN_SetupReceive(void); // configures the RX_OBJECT
void CAN_Init(void); // enables CAN0
void CAN_Send(uint32_t object, uint32_t id, uint8_t *data, uint32_t length); // loads the length of bytes needed from the data to the object
																																						 // then sends them to CAN
bool CAN_Receive(tCANMsgObject *frame, uint8_t *data); // Checks is new comes in. If it does, it fills the frame with data and if not nothing happens.
const char *CAN_ErrorName(uint32_t error); // this convert the CAN error code into a readable value 
void CAN_IntHandler(void);// is called whenever it receives an error from the CAN
void CAN0_Handler(void); // Calls the IntHandler
void LED_Init(void); // Sets the LED pins 
void LED_Show(uint8_t color); // lights the LED
void delay_ms(uint32_t ms); // blocks the delay in milliseconds
void init(void); // initializes the top that the main can call

// Set by the interrupt, read by main().
extern volatile uint32_t tx_done_count;    // frames sent and acknowledged
extern volatile bool rx_waiting;       // a received frame is waiting in RX_OBJECT
extern volatile uint32_t bus_error;  // last error seen on the bus
extern volatile bool bus_off;          // too many errors: controller stopped

#endif