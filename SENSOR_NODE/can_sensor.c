#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_can.h"
#include "inc/hw_gpio.h"
#include "inc/hw_ints.h"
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

// Set by the interrupt, read by main().
volatile uint32_t tx_done_count = 0;    // frames sent and acknowledged
volatile bool rx_waiting = false;       // a received frame is waiting in RX_OBJECT
volatile uint32_t bus_error = CAN_STATUS_LEC_NONE;  // last error seen on the bus
volatile bool bus_off = false;          // too many errors: controller stopped

// Set up RX_OBJECT to receive every frame: a received ID is accepted when
// (ID & mask) == (ui32MsgID & mask), and a mask of 0 matches everything.
void CAN_SetupReceive(void)
{
    tCANMsgObject radar;

    radar.ui32MsgID = 0;
    radar.ui32MsgIDMask = 0;
    radar.ui32Flags = MSG_OBJ_RX_INT_ENABLE | MSG_OBJ_USE_ID_FILTER;
    radar.ui32MsgLen = 8;
    radar.pui8MsgData = 0;
    ROM_CANMessageSet(CAN0_BASE, RX_OBJECT, &radar, MSG_OBJ_TYPE_RX);
}

// Set up CAN0 on PB4/PB5 at CAN_BIT_RATE, and its interrupt.
void CAN_Init(void)
{
    tCANBitClkParms bit_timing;

    // Set GPIO B4 and B5 as CAN0 Rx and Tx.
    ROM_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    GPIOPinConfigure(GPIO_PB4_CAN0RX);
    GPIOPinConfigure(GPIO_PB5_CAN0TX);
    ROM_GPIOPinTypeCAN(GPIO_PORTB_BASE, GPIO_PIN_4 | GPIO_PIN_5);

    ROM_SysCtlPeripheralEnable(SYSCTL_PERIPH_CAN0);
    ROM_CANInit(CAN0_BASE);

    // Set the bit rate and sample point (assumes the 16 MHz system clock).
    // Each bit is 16 time quanta (TQ) of 2 clocks: 16 MHz / 2 / 16 = 500 kbit/s.
    // The bus is read after 1 + 13 TQ, 87.5% of the way through the bit: the
    // usual sample point for 500 kbit/s, and Cangaroo's default.  All nodes
    // should use the same sample point.  (CANBitRateSet() would pick 56.25%.)
    bit_timing.ui32SyncPropPhase1Seg = 13;  // TQ before the sample point (plus 1 sync TQ)
    bit_timing.ui32Phase2Seg = 2;           // TQ after the sample point
    bit_timing.ui32SJW = 2;                 // max TQ a bit can stretch/shrink to stay in sync
    bit_timing.ui32QuantumPrescaler = 2;    // system clocks per TQ
    ROM_CANBitTimingSet(CAN0_BASE, &bit_timing);

    // Interrupt when a message object sends or receives a frame, and when the
    // controller's status changes (errors, or a frame went by OK).
    ROM_CANIntEnable(CAN0_BASE, CAN_INT_MASTER | CAN_INT_ERROR | CAN_INT_STATUS);
    ROM_IntEnable(INT_CAN0);

    // Start taking part in the bus.
    ROM_CANEnable(CAN0_BASE);

    CAN_SetupReceive();
}

// Send a frame with an 11-bit ID and 0-8 data bytes, using message object
// "object".  Returns right away; the controller sends it (retrying until
// another node acknowledges it), then the interrupt adds one to
// tx_done_count.
void CAN_Send(uint32_t object, uint32_t id, uint8_t *data, uint32_t length)
{
    tCANMsgObject tx_object;

    tx_object.ui32MsgID = id;
    tx_object.ui32MsgIDMask = 0;
    tx_object.ui32Flags = MSG_OBJ_TX_INT_ENABLE;
    tx_object.ui32MsgLen = length;
    tx_object.pui8MsgData = data;
    ROM_CANMessageSet(CAN0_BASE, object, &tx_object, MSG_OBJ_TYPE_TX);
}

// If a received frame is waiting, copy it into frame (its data bytes go into
// data, which must hold 8 bytes) and return true.  Otherwise return false.
bool CAN_Receive(tCANMsgObject *frame, uint8_t *data)
{
    if(!rx_waiting)
    {
        return false;
    }

    // Clear the flag first, so a frame arriving during the read isn't missed.
    rx_waiting = false;

    frame->pui8MsgData = data;
    ROM_CANMessageGet(CAN0_BASE, RX_OBJECT, frame, false);

    // CANMessageGet() reports the "frames lost" flag but doesn't clear it, so
    // it would show on every frame from now on.  Setting up the message
    // object again clears it.
    if(frame->ui32Flags & MSG_OBJ_DATA_LOST)
    {
        CAN_SetupReceive();
    }

    return true;
}

// A short description of a CAN error code, with the likely cause.
const char *CAN_ErrorName(uint32_t error)
{
    switch(error)
    {
        case CAN_STATUS_LEC_STUFF:
            return "stuff error (adapter at a different bit rate?)";
        case CAN_STATUS_LEC_FORM:
            return "form error (adapter at a different bit rate, or in FD mode?)";
        case CAN_STATUS_LEC_ACK:
            return "no ACK: no other node acknowledged the frame "
                   "(adapter not connected/opened? CANH/CANL wiring?)";
        case CAN_STATUS_LEC_BIT1:
            return "bit 1 error: sent recessive but the bus was dominant "
                   "(CANH/CANL shorted?)";
        case CAN_STATUS_LEC_BIT0:
            return "bit 0 error: sent dominant but the bus stayed recessive "
                   "(TX/RX swapped? S pin high? transceiver unpowered?)";
        case CAN_STATUS_LEC_CRC:
            return "CRC error (noise, or bit rate mismatch)";
        default:
            return "none";
    }
}

// CAN0 interrupt.  The controller reports one cause at a time: either a
// status change or the number of the message object that needs attention.
void CAN_IntHandler(void)
{
    uint32_t cause = ROM_CANIntStatus(CAN0_BASE, CAN_INT_STS_CAUSE);
    uint32_t status;
    uint32_t error;

    if(cause == CAN_INT_INTID_STATUS)
    {
        // Reading the status also clears this interrupt.
        status = ROM_CANStatusGet(CAN0_BASE, CAN_STS_CONTROL);

        // This interrupt also comes after every good frame, so only record
        // real errors (codes 1-6).
        error = status & CAN_STATUS_LEC_MSK;
        if(error >= CAN_STATUS_LEC_STUFF && error <= CAN_STATUS_LEC_CRC)
        {
            bus_error = error;
        }

        if(status & CAN_STATUS_BUS_OFF)
        {
            bus_off = true;
        }
    }
		else if(cause == RADAR){
			// One of our frames was sent and acknowledged, so the bus is working.
        ROM_CANIntClear(CAN0_BASE, cause);
        tx_done_count++;
        bus_error = CAN_STATUS_LEC_NONE;
		}
		else if(cause == RX_OBJECT){
				// A frame arrived.  main() reads it with CAN_Receive().
        ROM_CANIntClear(CAN0_BASE, RX_OBJECT);
        rx_waiting = true;
				bus_error = CAN_STATUS_LEC_NONE;
		}
}

void CAN0_Handler(void) {
		CAN_IntHandler();
}

#define LED_OFF   0
#define LED_RED   GPIO_PIN_1
#define LED_BLUE  GPIO_PIN_2
#define LED_GREEN GPIO_PIN_3

// Set up PF1-PF3 as outputs, with the LED off.
void LED_Init(void)
{
    ROM_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    ROM_GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, LED_RED | LED_BLUE | LED_GREEN);
    ROM_GPIOPinWrite(GPIO_PORTF_BASE, LED_RED | LED_BLUE | LED_GREEN, LED_OFF);
}

// Show one color (LED_RED, LED_GREEN, LED_BLUE) or LED_OFF.
void LED_Show(uint8_t color)
{
    ROM_GPIOPinWrite(GPIO_PORTF_BASE, LED_RED | LED_BLUE | LED_GREEN, color);
}

//*****************************************************************************
// Program
//*****************************************************************************

// The IDs of the frames this program sends.
#define COUNTER_ID 0x001        // periodic: the counter, once a second

// Wait about the given number of milliseconds.
// Each SysCtlDelay loop is 3 clocks.
void delay_ms(uint32_t ms)
{
    while(ms--)
    {
        ROM_SysCtlDelay(ROM_SysCtlClockGet() / 3000);
    }
}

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

    // Enable processor interrupts.
    ROM_IntMasterEnable();
}
