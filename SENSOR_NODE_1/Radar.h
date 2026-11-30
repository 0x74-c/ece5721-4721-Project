#ifndef RADAR_H
#define RADAR_H


// UART CONFIG //   PG. 902              START PG. 893
#define RCGCUART   (*((volatile unsigned long *)0x400FE618))  //provides software the Capability to enable and disable the UART   PG. 344
#define R1         0X2           //UART MODULE 1 ; PB0-Rx   PB1-Tx
#define R5 				 0X20           // UART MODULE 5 PE4RX aand PE5TX

// This is Sensor Left with the GPIO PORT B 
#define RCGCGPIO   (*((volatile unsigned long *)0x400FE608))  //provides software the Capability to enable and disable the GPIO   PG. 340
#define PORTB_EN   0X2          //GPIO PORT B  
#define PORTF_EN   0X20         //GPIO PORT F; PF1 RED LED
#define PORTE_EN   0X10          //GPIO PORT E;

#define GPIOAFSEL  (*((volatile unsigned long *)0x40005420))  //register is the mode control select register
#define AFSEL      0X3          //GPIO Alternate Function Select 

#define GPIODR2R   (*((volatile unsigned long *)0x40005500))
#define DRV2       0X3          //The corresponding GPIO pin has 2-mA drive

#define GPIOCTL    (*((volatile unsigned long *)0x4000552C))
#define CTL_U1     0X11
    
#define GPIOAMSEL  (*((volatile unsigned long *)0x40005528))  //analog mode select register   PG. 687
#define AMSEL      0X03          //CLEAR BITS 0 AND 1 ; 

#define GPIODEN    (*((volatile unsigned long *)0x4000551C))  //digital enable register   PG. 682
#define DEN        0X03          //SET BITS 0 AND 1 ; enable digital on PB0 and PB1

// This is Sensor Right with the GPIO PORT E
#define GPIOE_AFSEL (*((volatile unsigned long *)0x40024420)) 
#define GPIOE_DR2R (*((volatile unsigned long *)0x40024500)) 
#define GPIOE_DEN (*((volatile unsigned long *)0x4002451C)) //digital enable register   PG. 682
#define GPIOE_AMSEL (*((volatile unsigned long *)0x40024528)) //analog mode select register   PG. 687
#define GPIOE_CTL (*((volatile unsigned long *)0x4002452C)) // 
#define CTL_U5    0X00110000 // PE4 = 00010000 PE5 = 00100000

#define PIN_PORTE  0X30

// GPIO PORT F RED LED //  
#define GPIOFDIR   (*((volatile unsigned long *)0x40025400))  //DIRECTION, OUTPUT
#define GPIOFDEN   (*((volatile unsigned long *)0x4002551C))  //ENABLE REGISTER
#define GPIOFDATA  (*((volatile unsigned long *)0x400253FC))  //DATA REGISTER
#define RED        0X02          //SET IN DIR AND DEN, THEN TOGGLE IN DATA

// SYSTICK //   
#define STCTRL     (*((volatile unsigned long *)0xE000E010))  //SYSTICK CONTROL REGISTER
#define ST_ENABLE  0X1           //ENABLES TIMER
#define ST_CLKSRC  0X4           //SYSTEM CLOCK
#define ST_COUNT   0X10000       //10MS DELAY

#define STRELOAD   (*((volatile unsigned long *)0xE000E014))  //RELOAD VALUE
#define STCURRENT  (*((volatile unsigned long *)0xE000E018))   

// UART1 //   BASE 0x4000D000
// BAUD RATE //   BRD = UARTSysClk / (16 * baud) = 3.90625   PG. 903
#define SYS_CLK_HZ     16000000UL   //BASE CLOCK
#define RADAR_BAUD     256000UL     //RD-03E BAUD RATE: 256000      LD2420 BAUD RATE: 115200
#define BRD_DIV        (16UL * RADAR_BAUD)


// UART REGISTERS for the left sensor  //  PG. 904
#define UARTCTL    (*((volatile unsigned long *)0x4000D030)) //CTL REGISTER FOR UART   PG. 918
#define RXE        0X200   //UART Receive Enable
#define TXE        0X100   //UART Transmit Enable
#define UARTEN     0X1     //UART Enable

#define UARTIBRD   (*((volatile unsigned long *)0x4000D024)) //register is the integer part of the baud-rate divisor value   PG. 914
#define DIVINT     (SystemCoreClock / BRD_DIV)     //INTEGER VALUE OF BRD

//UARTFBRD[DIVFRAC] = integer(0.90625 * 64 + 0.5) = 58.5   =   3A
#define UARTFBRD   (*((volatile unsigned long *)0x4000D028))  //register is the fractional part of the baud-rate divisor value   PG. 915
#define DIVFRAC    (((SystemCoreClock % BRD_DIV) * 64UL + (BRD_DIV / 2UL)) / BRD_DIV)   //integer(frac * 64 + 0.5)    //FRACTIONAL VALUE OF BRD

#define UARTLCRH   (*((volatile unsigned long *)0x4000D02C)) //Serial parameters such as data length, parity, and stop bit selection are implemented in this register    PG. 916
#define WLEN       0X60    //8 BITS UART WORD LENGTH
#define FEN        0X10     //UART Enable FIFOs

#define UARTCC     (*((volatile unsigned long *)0x4000DFC8)) //register controls the baud clock source for the UART module   PG. 939
#define CS         0X0     //System clock (based on clock source and divisor factor)

#define UARTDMACTL (*((volatile unsigned long *)0x4000D048)) //register is the DMA control register   PG. 935
 
#define UARTDR     (*((volatile unsigned long *)0x4000D000)) // DATA REGISTER
#define DATA       0XFF    //LAST BYTE

#define UARTFR     (*((volatile unsigned long *)0x4000D018)) // FLAG REGISTER  PG. 911
#define RXFE       0X10    //the receive FIFO is empty


//UART REGISTERS for the right sensor // 

#define UART5CTL   (*((volatile unsigned long *)0x40011030)) //CTL REGISTER FOR UART   PG. 918
#define UART5IBRD  (*((volatile unsigned long *)0x40011024)) //UART Integer Baud-Rate Divisor (UARTIBRD) Pg 914
#define UART5FBRD   (*((volatile unsigned long *)0x40011028)) // UART Fractional Baud-Rate Divisor (UARTFBRD), Pg 915
#define UART5LCRH 	(*((volatile unsigned long *)0x4001102C)) // UART Line Control (UARTLCRH) Pg 916
#define UART5CC     (*((volatile unsigned long *)0x40011FC8)) // UART Clock Configuration (UARTCC) pg 939
#define UART5DMACTL (*((volatile unsigned long *)0x40011048)) //register is the DMA control register   PG. 935
 
#define UART5DR     (*((volatile unsigned long *)0x40011000)) // DATA REGISTER
#define UART5FR     (*((volatile unsigned long *)0x40011018)) // FLAG REGISTER  PG. 911
#define START      0XAA    // START FRAME
#define END        0X55    // END FRAME

extern volatile unsigned char RXDATA;       // LEFT RADAR DATA READINGS
extern volatile unsigned char FRAMEL[7];    // RADAR FRAME // AA AA YY XX XX 55 55 ; XX = DISTANCE   YY = STATUS
extern volatile unsigned long STATUSL;      // LEFT RADAR STATUS
extern volatile unsigned long DISTLL;       // LEFT RADAR DISTANCE AT LOW
extern volatile unsigned long DISTHL;       // LEFT RADAR DISTANCE AT HIGH
extern volatile unsigned long DISTL;        // LEFT RADAR DISTANCE 
extern volatile unsigned long PERIOD;       // Timer for the period
extern volatile unsigned long TICKS;        // Tick counter
extern volatile unsigned long DELAY;        // Delay for the inital clock to settle
extern volatile unsigned char FRAMER[7];    // RADAR FRAME // AA AA YY XX XX 55 55 ; XX = DISTANCE   YY = STATUS
extern volatile unsigned char RXDATAR;       // RIGHT RADAR DATA READINGS
extern volatile unsigned long STATUSR;      // RIGHT RADAR STATUS
extern volatile unsigned long DISTLR;       // RIGHT RADAR DISTANCE AT LOW
extern volatile unsigned long DISTHR;       // RIGHT RADAR DISTANCE AT HIGH
extern volatile unsigned long DISTR;        // RIGHT RADAR DISTANCE

void UART1_init(void);                      // configs UART1
void LED_init(void);                        // configs LED
void SYSTICK_init(void);                    // configs the Systick timer
void RADAR_init(void);                     // configs the radar
unsigned char RADAR_left(void);             // this polls the left radar
unsigned char RADAR_right(void);           // this polls the right radar


#endif