#ifndef CAN_SENSOR_H
#define CAN_SENSOR_H

#include <stdint.h>
#include <stdbool.h>
#include "driverlib/can.h"


#define CAN_BIT_RATE 500000     // for messages only; CAN_Init() sets the timing

#define RADAR          1        // message object that SENDS THE RADAR
#define RX_OBJECT      2        // message object that RECIEVES 

void CAN_SetupReceive(void);
void CAN_Init(void);
void CAN_Send(uint32_t object, uint32_t id, uint8_t *data, uint32_t length);
bool CAN_Receive(tCANMsgObject *frame, uint8_t *data);
const char *CAN_ErrorName(uint32_t error);
void CAN_IntHandler(void);
void CAN0_Handler(void);
void LED_Init(void);
void LED_Show(uint8_t color);
void delay_ms(uint32_t ms);
void init(void);

// Set by the interrupt, read by main().
extern volatile uint32_t tx_done_count;    // frames sent and acknowledged
extern volatile bool rx_waiting;       // a received frame is waiting in RX_OBJECT
extern volatile uint32_t bus_error;  // last error seen on the bus
extern volatile bool bus_off;          // too many errors: controller stopped

#endif