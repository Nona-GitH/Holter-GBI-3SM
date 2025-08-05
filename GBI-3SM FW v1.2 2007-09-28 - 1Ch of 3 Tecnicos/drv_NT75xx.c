

#include <inttypes.h>
#include <stdlib.h>

#include "AT91SAM7S256.h"
#define __inline extern inline
#include "lib_AT91SAM7S64.h"


#include "drv_NT75xx.h"

#define PAGES	(SCREEN_HEIGTH / 8)
#define COLUMNS SCREEN_WITH

//***** IO ACCESS
#ifdef GLCD_IO
#define READ_COMM()		ReadCommIo()
#define READ_DATA()		ReadDataIo()
#define WRITE_COMM(a)	WriteCommIo(a)
#define WRITE_DATA(a)	WriteDataIo(a)
#endif

#ifdef GLCD_BUS
#define READ_COMM()		(*((volatile uint8_t*)GLCD_COMM_ADD))
#define READ_DATA()		(*((volatile uint8_t*)GLCD_DATA_ADD))
#define WRITE_COMM(a)	((*((volatile uint8_t*)GLCD_COMM_ADD)) = a)
#define WRITE_DATA(a)	((*((volatile uint8_t*)GLCD_DATA_ADD)) = a)
#endif

#ifdef GLCD_IO

uint8_t ReadByteIo(void)
{
	uint8_t val;
	
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_RW) ;
	AT91F_PIO_CfgInput( AT91C_BASE_PIOA, DIS_BUS_MASK ) ;
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_CS) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_E ) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_E ) ;//dummy for delay
	val = (AT91F_PIO_GetInput( AT91C_BASE_PIOA ) >> DIS_BUS_SH) & 0x000000FF;
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_E) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_CS ) ;
	return val;
}

uint8_t ReadCommIo(void)
{
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_A0) ;
	return ReadByteIo();
}

uint8_t ReadDataIo(void)
{
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_A0) ;
	return ReadByteIo();
}

void WriteByteIo(uint8_t val)
{
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_RW) ;
	AT91F_PIO_CfgOutput( AT91C_BASE_PIOA, DIS_BUS_MASK ) ;
	AT91F_PIO_ForceOutput( AT91C_BASE_PIOA, val << DIS_BUS_SH);
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_CS) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_E ) ;
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_E) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_CS ) ;	
}

void WriteCommIo(uint8_t val)
{
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_A0) ;
	WriteByteIo(val);
}

void WriteDataIo(uint8_t val)
{
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_A0) ;
	WriteByteIo(val);
}
#endif

//------------------------------------------------------------------------
// Commands
#define LCD_BIAS_SET 	0xA2
#define RES_RATIO_SET	0x20
#define ELVO_MODE_SET	0x81
#define ELVO_REG_SET	0x00
#define POW_CTRL_SET	0x28
#define POW_ON_OFF		0xAE
#define FULL_ON_OFF		0xA4
#define SET_START_LINE	0x40
#define SET_PAGE_ADD	0xB0
#define SET_COL_ADD_H	0x10
#define SET_COL_ADD_L	0x00
#define SET_ADC_SELECT	0xA0
#define SET_NORM_REV	0xA6
#define READ_MOD_WRITE	0xE0
#define END_RMW			0xEE
#define RESET_FUNCTIONS	0xE2
#define SET_COM_SCAN	0xC0

//Bit def
//Status Byte
#define STATUS_BUSY		0x80
#define STATUS_ADC		0x40
#define STATUS_ON_OFF	0x20
#define STATUS_RESET	0x10

//SET_ADC_SELECT options
#define ADC_NORMAL	0x00
#define ADC_REVERSE	0x01
//SET_COM_SCAN optiond
#define COM_NORMAL	0x00
#define COM_REVERSE	0x0F


//------------------------------------------------------------------------
// INTERFACE FUNCTIONS

uint8_t col_off = 0;

void GLCD_SetOrientation(uint8_t reverse)
{
	if(reverse == 0){ //normal
		WRITE_COMM(SET_ADC_SELECT + ADC_NORMAL);
		WRITE_COMM(SET_COM_SCAN + COM_REVERSE);
		col_off = 0;
	} else { //reverse
		WRITE_COMM(SET_ADC_SELECT + ADC_REVERSE);
		WRITE_COMM(SET_COM_SCAN + COM_NORMAL);
		col_off = 4;
	}
}

void GLCD_SetContrast(uint8_t val)
{
	WRITE_COMM(ELVO_MODE_SET);
	WRITE_COMM(ELVO_REG_SET + (val > 63 ? 63 : val));
}

void GLCD_SetCurs(uint8_t col, uint8_t page)
{
	WRITE_COMM(SET_PAGE_ADD + (page & 7));
	col += col_off;
	WRITE_COMM(SET_COL_ADD_H + (col >> 4));
	WRITE_COMM(SET_COL_ADD_L + (col & 0x0F));
}

uint8_t GLCD_Init(void)
{
#ifdef GLCD_IO
	AT91F_PIO_CfgOutput( AT91C_BASE_PIOA, DIS_MASK ) ;
	AT91F_PIO_SetOutput( AT91C_BASE_PIOA, DIS_CS ) ;
	AT91F_PIO_ClearOutput( AT91C_BASE_PIOA, DIS_E) ;
	AT91F_PIO_CfgDirectDrive( AT91C_BASE_PIOA, DIS_BUS_MASK);
#endif
	
	while(READ_COMM() & (STATUS_RESET | STATUS_BUSY));
	
	//LCD (11)
	WRITE_COMM(LCD_BIAS_SET | 1);
	//ADC (8)
	WRITE_COMM(SET_ADC_SELECT | 0);
	//Comm output (15)
	WRITE_COMM(SET_COM_SCAN | (1 << 3));
	//res ratio (17)
	WRITE_COMM(RES_RATIO_SET | 5);
	//ElVo (18)
	GLCD_SetContrast(14);
	//Pow cont (16)
	WRITE_COMM(POW_CTRL_SET | 0x07);
	
	//start line (2)
	WRITE_COMM(SET_START_LINE + 0);
	
	//clear
	GLCD_FillScr(0);
	
	//disp on
	WRITE_COMM(POW_ON_OFF | 1);
	return 1;
}


uint8_t InvByte(uint8_t d)
{
	uint8_t i, out;
	for(i = 8; i; i--){
		out <<= 1;
		out |= d & 1;
		d >>= 1;
	}
	return out;
}


void GLCD_CopyFromBuff(uint8_t * buff, uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
	uint8_t *ptr;
	uint8_t i;
	
	h = (y + h - 1) / 8 - y / 8 + 1;	
	y = y / 8;
	for(; h; h--){
		GLCD_SetCurs(x, y);
		ptr = buff + y + (x * PAGES);
		for(i = w; i; i--){
			WRITE_DATA(InvByte(*ptr));
			ptr += PAGES;
		}
		y++;
	}
}

void GLCD_FillScr(uint8_t data)
{
	uint8_t x, y;
	
	data = InvByte(data);
	for(y = 0; y < PAGES; y++){
		GLCD_SetCurs(0, y);
		for(x = COLUMNS; x; x--) WRITE_DATA(data);
	}
}
//------------------------------------------------------------------------

