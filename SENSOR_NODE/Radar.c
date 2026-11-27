
#include <TM4C123.h>
#include "RADAR.h"

volatile unsigned char RXDATA = 0;
volatile unsigned char FRAME[7] = {0};    // RADAR FRAME // AA AA YY XX XX 55 55 ; XX = DISTANCE   YY = STATUS
volatile unsigned long STATUS = 0;  
volatile unsigned long DISTL = 0;  
volatile unsigned long DISTH = 0;
volatile unsigned long DIST = 0;
volatile unsigned long PERIOD = 50;
volatile unsigned long TICKS = 0;
volatile unsigned long DELAY;

void UART1_init(void){
	//ENABLE CLOCK             CLOCK GATING WAIT
	RCGCUART |= R1;
	RCGCGPIO |= PORTB_EN;
	DELAY = RCGCGPIO;       //dummy reads let the clocks settle
	(void)DELAY;
	//Disable the UART by clearing the UARTEN bit in the UARTCTL register.
	UARTCTL &= ~UARTEN;
	
	//Write the integer portion of the BRD to the UARTIBRD register.
	UARTIBRD = DIVINT;
	
	//Write the fractional portion of the BRD to the UARTFBRD register.
	UARTFBRD = DIVFRAC;
	
	//Write the desired serial parameters to the UARTLCRH register
	UARTLCRH = ( WLEN | FEN );
	
	//Configure the UART clock source by writing to the UARTCC register
	UARTCC = CS;
	
	//Enable the UART by setting the UARTEN bit in the UARTCTL register
	GPIOAFSEL |= AFSEL;
	GPIODR2R |= DRV2;
	GPIOCTL = (GPIOCTL & ~0XFFUL) | CTL_U1;
	GPIOAMSEL &= ~AMSEL;
	GPIODEN |= DEN;
	
	UARTCTL |= ( RXE | TXE | UARTEN );
}

void LED_init(void){
	volatile unsigned long DELAY;
	RCGCGPIO |= PORTF_EN;                  
	DELAY = RCGCGPIO;                       
	(void)DELAY;
	GPIOFDIR |= RED;                         
	GPIOFDEN |= RED;                         
	GPIOFDATA &= ~RED;      
}

void SYSTICK_init(void){
	STCTRL = 0;                              
	STRELOAD = (SystemCoreClock / 100UL) - 1UL;   
	STCURRENT = 0;                          
	STCTRL = ( ST_CLKSRC | ST_ENABLE ); 
}

void RADAR_init(void){
	SystemCoreClockUpdate();
	UART1_init();
	LED_init();
	SYSTICK_init();
}

unsigned char RADAR_read(void){
	
	unsigned char NEW = 0;                 // NEW FRAME
	
	while (1){
		if((UARTFR & RXFE) == 0){            // CHECKING FLAG TO SEE IF FIFO
			RXDATA = (UARTDR & DATA);          // ONLY TAKING THE FIRST 2 BYTES
			
			for (unsigned char i = 0; i < 6; i++){  
				FRAME[i] = FRAME[i + 1];         // FEEDING THE BYTES INTO THE READABLE FRAME
			}
			FRAME[6] = RXDATA;                 //ADDING NEW DATA TO FRAME
			
			if (FRAME[0] == START && FRAME[1] == START && FRAME[5] == END && FRAME[6] == END){     //CHECKING IF FRAME IS IN POSITION
				STATUS = FRAME[2];
				DISTL  = FRAME[3];
				DISTH  = FRAME[4];
				DIST   = DISTL | (DISTH << 8);
				
				if (DIST <= 20){            //OBJECT IS CLOSE
					PERIOD = 5;               //LED BLINK FASTER
				}
				else if (DIST >= 200){      //OBJECT IS FAR
					PERIOD = 50;              //LED BLINK SLOWER
				}
				else{                              
					PERIOD = 5 + ((DIST - 20) * (50 - 5)) / (200 - 20);  //SCALLING INBETWEEN
				}
				NEW = 1;
			}
		}
		
		if (STCTRL & ST_COUNT){                
			TICKS++;
			if (TICKS >= PERIOD){
				GPIOFDATA ^= RED;                  //BLINK RED LED
				TICKS = 0;
			}
		}
		return NEW;
	}
}