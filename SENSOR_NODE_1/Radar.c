
#include <TM4C123.h>
#include "Radar.h"

volatile unsigned char RXDATA = 0;         // LEFT RADAR DATA READINGS
volatile unsigned char FRAMEL[7] = {0};    // RADAR FRAME // AA AA YY XX XX 55 55 ; XX = DISTANCE   YY = STATUS
volatile unsigned long STATUSL = 0;        // LEFT RADAR STATUS
volatile unsigned long DISTLL = 0;         // LEFT RADAR DISTANCE AT LOW
volatile unsigned long DISTHL = 0;         // LEFT RADAR DISTANCE AT HIGH
volatile unsigned long DISTL= 0;           // LEFT RADAR DISTANCE 
volatile unsigned char FRAMER[7];          // RADAR FRAME // AA AA YY XX XX 55 55 ; XX = DISTANCE   YY = STATUS
volatile unsigned char RXDATAR;            // RIGHT RADAR DATA READINGS
volatile unsigned long STATUSR;            // RIGHT RADAR STATUS
volatile unsigned long DISTLR;             // RIGHT RADAR DISTANCE AT LOW
volatile unsigned long DISTHR;             // RIGHT RADAR DISTANCE AT HIGH
volatile unsigned long DISTR;              // RIGHT RADAR DISTANCE
volatile unsigned long PERIOD = 50;       // Timer for the period sitting 50 frequnecy
volatile unsigned long TICKS = 0;         // Tick counter
volatile unsigned long DELAY;             // Delay for the inital clock to settle

void UART1_init(void){    //LEFT RADAR (UART1 on Port B)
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
	
	UARTCTL |= ( RXE | TXE | UARTEN ); // enables rx tx and UART1
}

void UART5_init(void){    //RIGHT RADAR (UART5 on Port E)
   
	RCGCUART |= R5;         // Clock for UART5
	RCGCGPIO |= PORTE_EN;   // Clock for GPIO Port E
	DELAY = RCGCGPIO;       //dummy reads let the clocks settle
 (void)DELAY; 
	
	UART5CTL &= ~UARTEN;    // this disable the UART5 before it starts configuring

	UART5IBRD = DIVINT;     // Baud rate 115200
	UART5FBRD = DIVFRAC;    
	UART5LCRH = ( WLEN | FEN );// 8 bit plus FIFO
	UART5CC = CS;           // Goes into Clock Source
	GPIOE_AMSEL &= ~PIN_PORTE; // Analog off on Port E4 and E5
	GPIOE_AFSEL |= PIN_PORTE; 
	GPIOE_DR2R  |= PIN_PORTE; 
	GPIOE_CTL = (GPIOE_CTL & ~0x00FF0000UL) | CTL_U5; // this clears the PE4/PE5 fields
	GPIOE_DEN   |= PIN_PORTE; // Digital Read is on

	UART5CTL |= ( RXE | TXE | UARTEN ); // enables rx tx and UART5

}
void LED_init(void){ 
	volatile unsigned long DELAY;  
	RCGCGPIO |= PORTF_EN;          //	Clock for port F
	DELAY = RCGCGPIO;              //  Waits for the clock to settle      
	(void)DELAY;
	GPIOFDIR |= RED;               // RED LED outputted       
	GPIOFDEN |= RED;               // Digital enable for the LED pin         
	GPIOFDATA &= ~RED;             // This is for when the LED is off from the start
}

void SYSTICK_init(void){ 
	STCTRL = 0;                                 // Stop Systick       
	STRELOAD = (SystemCoreClock / 100UL) - 1UL;  // counts the clock down every 10 ms  
	STCURRENT = 0;                               // Clears the current count               
	STCTRL = ( ST_CLKSRC | ST_ENABLE );          // uses system clock and enables
}

void RADAR_init(void){ // includes top level for other voids
	SystemCoreClockUpdate();
	UART1_init();
	UART5_init();
	LED_init();
	SYSTICK_init();
}

unsigned char RADAR_left(void){
	
	unsigned char NEW = 0;                 // NEW FRAME
	
	while (1){
		if((UARTFR & RXFE) == 0){            // CHECKING FLAG TO SEE IF FIFO
			RXDATA = (UARTDR & DATA);          // ONLY TAKING THE FIRST 2 BYTES
			
			for (unsigned char i = 0; i < 6; i++){  
				FRAMEL[i] = FRAMEL[i + 1];         // FEEDING THE BYTES INTO THE READABLE FRAME
			}
			FRAMEL[6] = RXDATA;                 //ADDING NEW DATA TO FRAME
			
			if (FRAMEL[0] == START && FRAMEL[1] == START && FRAMEL[5] == END && FRAMEL[6] == END){     //CHECKING IF FRAME IS IN POSITION
				STATUSL = FRAMEL[2];
				DISTLL  = FRAMEL[3];
				DISTHL  = FRAMEL[4];
				DISTL   = DISTLL | (DISTHL << 8);
				
				if (DISTL <= 20){            //OBJECT IS CLOSE
					PERIOD = 5;               //LED BLINK FASTER
				}
				else if (DISTL >= 200){      //OBJECT IS FAR
					PERIOD = 50;              //LED BLINK SLOWER
				}
				else{                              
					PERIOD = 5 + ((DISTL - 20) * (50 - 5)) / (200 - 20);  //SCALLING INBETWEEN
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

unsigned char RADAR_right(void){
	
	unsigned char NEW = 0;                 // NEW FRAME
	
	while (1){
		if((UART5FR & RXFE) == 0){            // CHECKING FLAG TO SEE IF FIFO
			RXDATAR = (UART5DR & DATA);          // ONLY TAKING THE FIRST 2 BYTES
			
			for (unsigned char i = 0; i < 6; i++){  
				FRAMER[i] = FRAMER[i + 1];         // FEEDING THE BYTES INTO THE READABLE FRAME
			}
			FRAMER[6] = RXDATAR;                 //ADDING NEW DATA TO FRAME
			
			if (FRAMER[0] == START && FRAMER[1] == START && FRAMER[5] == END && FRAMER[6] == END){     //CHECKING IF FRAME IS IN POSITION
				STATUSR = FRAMER[2];
				DISTLR  = FRAMER[3];
				DISTHR  = FRAMER[4];
				DISTR  = DISTLR | (DISTHR << 8);
				
				if (DISTR <= 20){            //OBJECT IS CLOSE
					PERIOD = 5;               //LED BLINK FASTER
				}
				else if (DISTR >= 200){      //OBJECT IS FAR
					PERIOD = 50;              //LED BLINK SLOWER
				}
				else{                              
					PERIOD = 5 + ((DISTR - 20) * (50 - 5)) / (200 - 20);  //SCALLING INBETWEEN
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