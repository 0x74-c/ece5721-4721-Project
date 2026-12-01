
#include <TM4C123.h>
#include "DISPLAY.h"

void delayMs(unsigned long ms)  //PULLED FROM CAN DEMO
{
    volatile unsigned long i;
    while (ms--)
    for (i = 0; i < 7000; i++) { }   // ~1 ms at 50 MHz
}

void SSI_Init(void)    ////KRISTIAN S
{
    RCGCGPIO  |= RA;      //  ENABLE THE PORT A CLOCK
    RCGCSSI   |= R0;      //  ENABLE THE SSI MODULE-1 CLOCK
    while ((PRGPIO  & RA)  == 0) { }
    while ((PRSSI & R0) == 0) { }
		
		GPIOAFSEL |= (PA2 | PA3 | PA5);
		GPIOPCTL  &=  ~0X00F0FF00; //CLEAR
		GPIOPCTL  |= (PMC2 | PMC3 | PMC5);
		GPIODEN   |= DEN;
		GPIODIR   |= OUTBOUND;
		GPIOPUR   |= SSI0CLK;
		
		SSICR1    &= ~SSE;  //SSI DISABLED 
		SSICR1    &= ~MS;   // MASTER MODE
		SSICC     = CS;     // CLOCK SOURCE
		SSICPSR   = CPSDVSR;// CLOCK PRESCALE DIVISOR
		SSICR0    = ((SCR << 8) | DSS);
		SSICR1    |= SSE;   // SSI ENABLE
		
		LCD_Reset();
		
}

void SSI_Send(unsigned char data)    ////KRISTIAN S
{
		while ((SSISR & TNF) ==0) {}   // WAIT UNTIL TX FIFO HAS ROOM
		SSIDR = data;                // PUT BYTE IN FIFO
		while (SSISR & BSY) {}         // WAIT UNTIL BYTE IS FULLY SENT
}

void LCD_Command(unsigned char cmd)  //DC   ////KRISTIAN S
{
		GPIODATA &= ~PA6;   // DC = 0 - COMMAND
		SSI_Send(cmd);
}

void LCD_Data(unsigned char data)    //DC   ////KRISTIAN S
{
		GPIODATA |= PA6;   // DC = 1 - DATA
		SSI_Send(data);
}

void LCD_Reset(void)                         ////KRISTIAN S
{
		GPIODATA |= PA7;   // RST HIGH
		delayMs(10);
		GPIODATA &= ~PA7;  // RST LOW
		delayMs(20);
		GPIODATA |= PA7;   // RST HIGH
		delayMs(150);
	
		LCD_Command(0X01);  delayMs(150);   // software reset
		LCD_Command(0X11);  delayMs(150);   // sleep out
		LCD_Command(0X29);                  // display on
}

void LCD_SetWindow(unsigned short x0, unsigned short y0,   ////KRISTIAN S
                   unsigned short x1, unsigned short y1){
    LCD_Command(0x2A);              // CASET  START OF X
    LCD_Data(x0 >> 8); 
    LCD_Data(x0 & 0xFF);
    LCD_Data(x1 >> 8); 
    LCD_Data(x1 & 0xFF);

    LCD_Command(0x2B);              // RASET  START OF Y
    LCD_Data(y0 >> 8); 
    LCD_Data(y0 & 0xFF);
    LCD_Data(y1 >> 8); 
    LCD_Data(y1 & 0xFF);

    LCD_Command(0x2C);              // RAMWR  RESTART AT START
}

