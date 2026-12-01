#ifndef DISPLAY_H             ////KRISTIAN S
#define DISPLAY_H

//--- LCD ---//
#define PA6       0X40    // DC
#define PA7       0X80    // RST

#define LCD_W     320     // WIDTH
#define LCD_H     480     // HEIGHT

//--- SSI0 INIT---///

#define RCGCSSI   (*((volatile unsigned long *)0x400FE61C))  // register provides software the capability to enable and disable the SSI modules in Run mode
#define R0        0X1    // SSI Module 0 Run Mode Clock Gating Control
#define PRSSI     (*((volatile unsigned long *)0x400FEA1C))  //SSI Circuit Peripheral Ready

#define RCGCGPIO  (*((volatile unsigned long *)0x400FE608))  // register provides software the capability to enable and disable the GPIO modules in Run mode
#define RA        0X1    // GPIO Port A Run Mode Clock Gating Control
#define PRGPIO    (*((volatile unsigned long *)0x400FEA08))  //General-Purpose Input/Output Peripheral Ready

#define GPIOAFSEL (*((volatile unsigned long *)0x40004420))  // Register is the mode control select register
#define PA2       0X4   // SSI0Clk
#define PA3       0X8   // SSI0Fss
#define PA5       0X20  // SSI0Tx

#define GPIOPCTL  (*((volatile unsigned long *)0x4000452C))  //register is used in conjunction with the GPIOAFSEL register and selects the specific peripheral
#define PMC2      0X200       // Port Mux Control2
#define PMC3      0X2000      // Port Mux Control3
#define PMC5      0X200000    // Port Mux Control5

#define GPIODEN   (*((volatile unsigned long *)0x4000451C))  //register is the digital enable register
#define DEN       (PA2 | PA3 | PA5 | PA6 | PA7)

#define GPIOPUR   (*((volatile unsigned long *)0x40004510))  //register is the pull-up control register
#define SSI0CLK   0X4      //PA2

#define GPIODIR   (*((volatile unsigned long *)0x40004400))
#define OUTBOUND  (PA6 | PA7)

#define GPIODATA  (*((volatile unsigned long *)0x400043FC))  //register is the Port A data register

#define SSICR0    (*((volatile unsigned long *)0x40008000))  //register contains bit fields that control various functions with in the SSI module
#define SCR       0       // SSI Serial Clock Rate - 1
#define SPH       0X80    // SSI Serial Clock Phase
#define SPO       0X40    // SSI Serial Clock Polarity
#define FRF       0X00    // Free scale SPI Frame Format
#define DSS       0X7     // SSI Data Size Select 8-bit data

#define SSICR1    (*((volatile unsigned long *)0x40008004))  //register contains bit fields that control various functions with in the SSI module
#define SSE       0X2     //SSI Synchronous Serial Port Enable
#define MS        0X4     //The SSI is configured as amaster - 0  /  The SSI is configured as a slave - 1

#define SSICC     (*((volatile unsigned long *)0x40008FC8))  //register controls the baud clock source for the SSI module
#define CS        0X0     //System clock (based on clock source and divisor factor)

#define SSICPSR   (*((volatile unsigned long *)0x40008010))  //register specifies the division factor which is used to derive the SSInClk from the system clock
#define CPSDVSR   4     //SSI Clock Prescale Divisor SSInClk = SysClk / (CPSDVSR * (1 + SCR)) 

#define SSIDR     (*((volatile unsigned long *)0x40008008))  //the entry in the receive FIFO that is pointed to by the current FIFO read pointer is accessed
#define DATA      0XFFFF  //SSI Receive / Transmit Data

#define SSISR     (*((volatile unsigned long *)0x4000800C))  //register contains bits that indicate the FIFO fill status and the SSI busy status
#define BSY       0X10    //SSI Busy Bit
#define RFF       0X8     //SSI Receive FIFO Full
#define RNE       0X4     //SSI Receive FIFO Not Empty
#define TNF       0X2     //SSI Transmit FIFO Not Full
#define TFE       0X1     //SSI Transmit FIFO Empty
///////////////////////////////////////////////////////////////////////////////////////////////////////

//--- DISPLAY MESSAGE ---//
#define MESSAGE   "HELLO WORLD!"
#define TEXT_SIZE    3
#define TEXT_COLOR   WHITE
#define BG_COLOR     BLACK

#define WHITE      0XFFFF
#define BLACK      0X0000

void SSI_Init(void);
void SSI_Send(unsigned char data);
void LCD_Command(unsigned char cmd);  //DC
void LCD_Data(unsigned char data);    //DC
void LCD_Reset(void);
void delayMs(unsigned long ms);

void LCD_SetWindow(unsigned short x0, unsigned short y0,
                   unsigned short x1, unsigned short y1);


#endif