//*----------------------------------------------------------------------------
//*         ATMEL Microcontroller Software Support  -  ROUSSET  -
//*----------------------------------------------------------------------------
//* The software is delivered "AS IS" without warranty or condition of any
//* kind, either express, implied or statutory. This includes without
//* limitation any warranty or condition with respect to merchantability or
//* fitness for any particular purpose, or against the infringements of
//* intellectual property rights of others.
//*----------------------------------------------------------------------------
//* File Name           : main.c
//* Object              : main application written in C
//* Creation            : JPP   16/Jun/2004
//*----------------------------------------------------------------------------

// Include Standard files
#include "Board.h"

/* Global variables */
#define SPEED 		(MCKKHz/10)
unsigned int LedSpeed = SPEED *50 ;
const int led_mask[8]= {LED1, LED2, LED3, LED4};

typedef unsigned char uint8_t;

#define DIS_CS (1<<9)
#define DIS_RW (1<<21)
#define DIS_E (1<<22)
#define DIS_A0 (1<<23)
#define DIS_BUS_SH 24
#define DIS_BUS_MASK (0x000000FF << DIS_BUS_SH)
#define DIS_MASK (DIS_CS | DIS_RW | DIS_E | DIS_A0 | DIS_BUS_MASK)

#define LCD_BIAS_SET 	0xA2
#define RES_RATIO_SET	0x20
#define ELVO_MODE_SET	0x81
#define ELVO_REG_SET	0
#define POW_CTRL_SET	0x28
#define POW_ON_OFF		0xAE
#define FULL_ON_OFF		0xA4

void WriteDispCom(int comm)
{
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_A0 | DIS_RW) ;
	AT91F_PIO_ForceOutput( AT91C_BASE_PIOA, comm << DIS_BUS_SH);
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_CS) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_E ) ;
	//delay
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_E) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_CS ) ;	
}

void WriteDispData(int data)
{
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_RW) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_A0) ;
	AT91F_PIO_ForceOutput( AT91C_BASE_PIOA, data << DIS_BUS_SH);
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_CS) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_E ) ;
	//delay
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_E) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_CS ) ;	
}

void DisplayTest(void)
{
	AT91F_PIO_CfgOutput( AT91C_BASE_PIOA, DIS_MASK ) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_CS ) ;
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_E) ;
	AT91F_PIO_CfgDirectDrive( AT91C_BASE_PIOA, DIS_BUS_MASK);
	
	WriteDispCom(LCD_BIAS_SET | 1);
	WriteDispCom(RES_RATIO_SET | 2);
	WriteDispCom(ELVO_MODE_SET);
	WriteDispCom(ELVO_REG_SET + 32);
	WriteDispCom(POW_CTRL_SET | 0x07);
	WriteDispCom(POW_ON_OFF | 1);
	//WriteDispCom(FULL_ON_OFF | 1);
	WriteDispData(0xFF);
	WriteDispData(0x00);
	WriteDispData(0xAA);
	WriteDispData(0x55);
	
	
}

void change_contrast ( void )
{//* Begin
    static int contrast = 32;
	
	if ( (AT91F_PIO_GetInput(AT91C_BASE_PIOA) & SW1_MASK) == 0 )
    {
        //if ( LedSpeed > SPEED ) LedSpeed -=SPEED ;
		contrast++;
		WriteDispCom(ELVO_MODE_SET);
		WriteDispCom(ELVO_REG_SET + contrast);
    }
    if ( (AT91F_PIO_GetInput(AT91C_BASE_PIOA) & SW3_MASK) == 0 )
    {
        //if ( LedSpeed < MCK ) LedSpeed +=SPEED ;
		contrast--;
		WriteDispCom(ELVO_MODE_SET);
		WriteDispCom(ELVO_REG_SET + contrast);
    }
}//* End


//*--------------------------------------------------------------------------------------
//* Function Name       : change_speed
//* Object              : Adjust "LedSpeed" value depending on SW1 and SW2 are pressed or not
//* Input Parameters    : none
//* Output Parameters   : Update of LedSpeed value.
//*--------------------------------------------------------------------------------------
static void change_speed ( void )
{//* Begin
    if ( (AT91F_PIO_GetInput(AT91C_BASE_PIOA) & SW1_MASK) == 0 )
    {
        if ( LedSpeed > SPEED ) LedSpeed -=SPEED ;
    }
    if ( (AT91F_PIO_GetInput(AT91C_BASE_PIOA) & SW3_MASK) == 0 )
    {
        if ( LedSpeed < MCK ) LedSpeed +=SPEED ;
    }
}//* End


//*--------------------------------------------------------------------------------------
//* Function Name       : wait
//* Object              : Software waiting loop
//* Input Parameters    : none. Waiting time is defined by the global variable LedSpeed.
//* Output Parameters   : none
//*--------------------------------------------------------------------------------------
static void wait ( void )
{//* Begin
    unsigned int waiting_time ;
    change_speed () ;
    for(waiting_time = 0; waiting_time < LedSpeed; waiting_time++) ;
}//* End

//*--------------------------------------------------------------------------------------
//* Function Name       : Main
//* Object              : Software entry point
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
int main(void)
{//* Begin
    int i;
    // First, enable the clock of the PIO
       AT91F_PMC_EnablePeriphClock ( AT91C_BASE_PMC, 1 << AT91C_ID_PIOA ) ;

    // then, we configure the PIO Lines corresponding to LED1 to LED4
    // to be outputs. No need to set these pins to be driven by the PIO because it is GPIO pins only.
       AT91F_PIO_CfgOutput( AT91C_BASE_PIOA, LED_MASK ) ;

    // Clear the LED's. On the EB55 we must apply a "1" to turn off LEDs
       AT91F_PIO_SetOutput( AT91C_BASE_PIOA, LED_MASK ) ;

	//encendido SD CARD
      // AT91F_PIO_CfgOutput( AT91C_BASE_PIOA, 1<<10 ) ;
      // AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, 1<<10 ) ;


	//Prueba speaker
		AT91F_PIO_CfgInput(AT91C_BASE_PIOA, SW1_MASK);
		AT91F_PIO_CfgPullup(AT91C_BASE_PIOA, SW1_MASK);
		AT91F_PIO_CfgOutput( AT91C_BASE_PIOA, 1<<0 ) ;
#define DELAY 1250
		for(;;){
			if ( (AT91F_PIO_GetInput(AT91C_BASE_PIOA) & SW1_MASK) == 0 ){
				for(i = DELAY; i; i--)
					AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, 1<<0 );
			for(i = DELAY; i; i--)
				AT91F_PIO_SetOutput( AT91C_BASE_PIOA, 1<<0 ) ;}
		}


    // Loop forever
    //for (;;)
    //{
        // Once a Shot on each led
	for ( i=0 ; i < NB_LEB ; i++ )
        {
	    AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, led_mask[i]) ;
	    wait();
	    AT91F_PIO_SetOutput( AT91C_BASE_PIOA, led_mask[i] ) ;
	    wait();
        }// End for
        // Once a Shot on each led
        for ( i=(NB_LEB-1) ; i >= 0 ; i-- )
        {
	    AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, led_mask[i]) ;
	    wait();
	    AT91F_PIO_SetOutput( AT91C_BASE_PIOA, led_mask[i] ) ;
	    wait();
        }
    //}// End for
	
	
	DisplayTest();
	
	for(;;){
		change_contrast();
		wait();
	}
	
}//* End
