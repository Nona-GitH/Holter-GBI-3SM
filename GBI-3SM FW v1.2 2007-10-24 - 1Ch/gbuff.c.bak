
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

#include "AT91SAM7S256.h"
#define __inline extern inline
#include "lib_AT91SAM7S64.h"

#include "gbuff.h"

#define ROWS	(BUFF_HEIGTH / 8)
#define COLUMNS BUFF_WITH

uint8_t gbuff[ROWS*COLUMNS];
uint8_t *buffPtr;
uint16_t mod_x0 = BUFF_WITH - 1;
uint16_t mod_y0 = BUFF_HEIGTH - 1;
uint16_t mod_x1 = 0;
uint16_t mod_y1 = 0;

void GLCD_CopyFromBuff(uint8_t * buff, uint16_t x, uint16_t y, uint16_t w, uint16_t h); //Tiene que estar definida e implementada por el driver de display

void GBUFF_CopyToDisplay(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
	GLCD_CopyFromBuff((uint8_t*)gbuff, x, y, w, h);
}

void RegModZone(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
	if(x0 < mod_x0) mod_x0 = x0;
	if(y0 < mod_y0) mod_y0 = y0;
	if(x1 > mod_x1) mod_x1 = x1;
	if(y1 > mod_y1) mod_y1 = y1;
}

void GBUFF_ActDisplay(void)
{
	if(mod_x0 <= mod_x1 &&  mod_y0 <= mod_y1)
		GBUFF_CopyToDisplay(mod_x0, mod_y0, mod_x1 - mod_x0 + 1, mod_y1 - mod_y0 + 1);
	mod_x0 = BUFF_WITH - 1;
	mod_y0 = BUFF_HEIGTH - 1;
	mod_x1 = 0;
	mod_y1 = 0;
}


//------------------------------------------------------------------------
// BMP FUNCTIONS
uint8_t shift, rshift, imask, emask, bmpBH, rem, bmpYi, bmpW, rep;
uint16_t bi;
uint8_t writeMode = 0, textAlign = 0;
uint8_t * pCurrFont;
uint16_t x, y, tw, th, minX = 0, maxX = BUFF_WITH - 1;

void GBUFF_Set_xy(uint16_t sx, uint16_t sy)
{
	x = sx;
	y = sy;
}

void GBUFF_FillScr(uint8_t data)
{
	memset(gbuff, data, sizeof(gbuff));
	RegModZone(0, 0, BUFF_WITH - 1, BUFF_HEIGTH - 1);
}

void GBUFF_ClrScr(void)
{
	GBUFF_FillScr(0);
	GBUFF_Set_xy(0,0);
}

void GBUFF_IniPutBmp(uint16_t lx, uint16_t ly, uint16_t w, uint16_t h)
{
	shift = ly % 8;
	rshift = 8 - shift;
	bi = ly / 8 + lx * ROWS;
	buffPtr = (uint8_t*)gbuff + bi;
	imask = ~(0xFF >> shift);
	emask = 0xFF >> ((ly + h - 1) % 8 + 1);
	bmpYi = bmpBH = (ly + h - 1) / 8 - ly / 8 + 1;
	rem = 0;
	bmpW = w;
	if(bmpBH > ((h + 7) / 8))rep = 1;
	else rep = 0;
	RegModZone(lx, ly, lx + w - 1, ly + h - 1);
}



uint8_t PutByteBmp(uint8_t d)
{
	uint8_t out, mask;
	
	do{
		if(writeMode & 0x80) d = ~d;
		out = rem | (d >> shift);
		rem = d << rshift;
		
		mask = 0;
		if(bmpYi == bmpBH) mask = imask;
		if(bmpYi == 1) mask |= emask;

		d = *buffPtr;
		
		switch(writeMode & 0x03)
		{
		case WM_OP_EQU:
			out = (d & mask) | (out & ~mask);
			break;
		case WM_OP_OR:
			out = d | (out & ~mask);
			break;
		case WM_OP_AND:
			out = d & (out | mask);
			break;
		case WM_OP_XOR:
			out = d ^ (out & ~mask);
			break;
		}

		*buffPtr++ = out;
		
		if(--bmpYi == 0)
		{
			if(--bmpW == 0) return 0;
			bi += ROWS;
			buffPtr = (uint8_t*)gbuff + bi;
			rem = 0;	
			bmpYi = bmpBH;
		}
		
		d = 0;
	}while(rep && bmpYi == 1);
	
	return 1;
}


void GBUFF_PutWin32Bmp(const uint8_t *bmp, uint16_t lx, uint16_t ly)
{
	uint16_t w, h;
	uint8_t inv;
	uint8_t *ptr;
	uint8_t BH, col_off;
	
	memcpy(&h, bmp+18, 2);
	memcpy(&w, bmp+22, 2);
	if(bmp[54] == 0) inv = 0xFF;
	else inv = 0;
	GBUFF_IniPutBmp(lx, ly, w, h);
	
	BH = (h + 7) / 8;
	col_off = ((h + 31) / 32) * 4;
	bmp += 62;
	for(; w; w--){
		ptr = bmp;
		for(uint8_t i = BH; i; i--)
			if(PutByteBmp((*ptr++) ^ inv) == 0) return;
		bmp += col_off;
	}
}



void GBUFF_PutBmp(const uint8_t *bmp, uint16_t lx, uint16_t ly, uint16_t w, uint16_t h)
{
	GBUFF_IniPutBmp(lx, ly, w, h);
	while(PutByteBmp(*bmp++));
}


void GBUFF_FillRec(uint8_t pat, uint16_t lx, uint16_t ly, uint16_t w, uint16_t h)
{
	GBUFF_IniPutBmp(lx, ly, w, h);
	while(PutByteBmp(pat));
}




int8_t GBUFF_PutChar(uint8_t c)
{
	uint8_t w, h;
	uint8_t *glyphAdd;
	uint16_t off;
	
	memcpy(&off, pCurrFont + c * 2, 2);
	//off = pgm_read_word(pCurrFont + c * 2);
	if(off != 0xFFFF)
	{
		glyphAdd = pCurrFont + off + 512;
		w = *glyphAdd++;
		if(x < minX || (x + w - 1) > maxX){
			x += w;
			return -1;
		}
		h = *glyphAdd++;
		GBUFF_PutBmp(glyphAdd, x, y, w, h);
		x += w;
	}
	return 0;
}

void AcumCharSize(uint8_t c)
{
	uint8_t* glyphAdd;
	uint16_t off;
	
	memcpy(&off, pCurrFont + c * 2, 2);
	//off = pgm_read_word(pCurrFont + c * 2);
	if(off != 0xFFFF)
	{
		glyphAdd = pCurrFont + off + 512;
		tw += *glyphAdd++;
		th = *glyphAdd++;
	}
}

// ***********************  prueba andrea *************************************************** 

int8_t GBUFF_PutText_xy(char *str, uint16_t lx, uint16_t ly)
{
	uint8_t c;

	if(textAlign != 0){
		//char *aux = str;
		//tw = th = 0;
		//while((c = *aux++) != 0)
			//AcumCharSize(c);
		if(textAlign & TA_V_MID) ly -= (th + 1) / 2;
		else if(textAlign & TA_V_BOT) ly -= th;
		if(textAlign & TA_H_MID) lx -= (tw + 1) / 2;
		else if(textAlign & TA_H_RIGTH) lx -= tw;
	}
	
	int8_t res = 0;
	GBUFF_Set_xy(lx, ly);
	while((c = *str++) != 0)
		if(GBUFF_PutChar(c) < 0) res--;
	
	return res;
}


/* idea original 
int8_t GBUFF_PutText_xy(char *str, uint16_t lx, uint16_t ly)
{
	uint8_t c;

	if(textAlign != 0){
		char *aux = str;
		tw = th = 0;
		while((c = *aux++) != 0)
			AcumCharSize(c);
		if(textAlign & TA_V_MID) ly -= (th + 1) / 2;
		else if(textAlign & TA_V_BOT) ly -= th;
		if(textAlign & TA_H_MID) lx -= (tw + 1) / 2;
		else if(textAlign & TA_H_RIGTH) lx -= tw;
	}
	
	int8_t res = 0;
	GBUFF_Set_xy(lx, ly);
	while((c = *str++) != 0)
		if(GBUFF_PutChar(c) < 0) res--;
	
	return res;
}

*/ // *************  fin prueba andrea ***********************************

void GBUFF_SetWriteMode(uint8_t mode)
{
	writeMode = mode;
}

void GBUFF_SetFont(const uint8_t * pFont)
{
	pCurrFont = pFont;
}

void GBUFF_SetTextAlign(uint8_t align)
{
	textAlign = align;
}

void GBUFF_SetTextLimits(uint16_t x0, uint16_t x1)
{
	minX = x0;
	maxX = x1;
}

//Drawing Functions
void GBUFF_SetPixel(uint8_t lx, uint8_t ly)
{
	*(gbuff + ly / 8 + lx * ROWS) |= 0x80 >> (ly % 8);	
	RegModZone(lx, ly, lx, ly);
}

int Abs(int d)
{
	return d >= 0 ? d : -d;
}

void GBUFF_LineTo(int lx, int ly)
{
	int dy = ly - y;
	int incy = dy >= 0 ? 1 : -1;
	dy = Abs(dy);
	int dx = lx - x;
	int incx = dx >= 0 ? 1 : -1;
	dx = Abs(dx);
	int accy = 0;
	int accx = 0;
	int dx_2 = (dx + 1) / 2;
	int dy_2 = (dy + 1) / 2;
	int i;

	GBUFF_SetPixel(x, y);
	GBUFF_SetPixel(lx, ly);

	if(dx >= dy){
		for(i = dx - 1; i; i--){
			accy += dy;
			if(accy >= dx_2) {
				y += incy;
				accy -= dx;
			}
			x += incx;
			GBUFF_SetPixel(x, y);
		}
	} else {
		for(i = dy - 1; i; i--){
			accx += dx;
			if(accx >= dy_2) {
				x += incx;
				accx -= dy;
			}
			y += incy;
			GBUFF_SetPixel(x, y);
		}
	}
	x = lx;
	y = ly;
}

void GBUFF_RectTo(uint8_t lx, uint8_t ly)
{
	uint8_t x0=x, y0=y;
	GBUFF_LineTo(lx, y0);
	GBUFF_LineTo(lx, ly);
	GBUFF_LineTo(x0, ly);
	GBUFF_LineTo(x0, y0);
	x = lx;
	y = ly;
}

void GBUFF_SetAllModif(void)
{
	RegModZone(0, 0, BUFF_WITH - 1, BUFF_HEIGTH - 1);
}

void GBUFF_RefDisplay(void)
{
	GBUFF_CopyToDisplay(0, 0, BUFF_WITH - 1, BUFF_HEIGTH - 1);
}

//******************************************************************************************
/* Drawing Header andrea
	Lo que se busca es graficar el header de manera automatica en cada una de las pantallas 
	Para ello hay que construir las coordenadas de manera automatica en funcion de la lon-
	gitud en caracteres del titulo de la pantalla y los pixel que la misma ocupa.
	La idea seria que AppScreens.c cada ves que llama a graficar a una pantalla 
	(ej. "void CH2_Screen(void)" ) dentro de ella se llame a una funcion en la cual se pase:
		*titulo de la pantalla en forma de texto y en el idioma correspondiente
		*elnumero de pantala de la que se trata (0 ... N_Screens-1) 
	y esta funcion realiza la grafica de las lineas del Header calculando auto maticamente 
	las coordenadas de graficas. 
*/
//*******************************************************************************************
int NScreens; 

void GBUFF_SetNumberScreens(int Num) 
{
  NScreens = Num;
}

#define HeaderH		8				// heigth of the header
#define OffSetX		5				// margen en X
#define MargenT		5				// margen del texto para que no salga sobre el tab

uint8_t HeaderW = BUFF_WITH - 1;	// ancho util del LCD

void GBUFF_DrawHeader(char *str, int PosHeader) 
{
	uint8_t c, Xi, Yi, deltax;
	
	char *aux = str;
	tw = th = 0;
	while((c = *aux++) != 0)
		AcumCharSize(c);
	
	tw += MargenT;	
	
	deltax = (HeaderW - (2 * OffSetX) - tw) / (NScreens - 1); // with of hide tabs 
	
	Xi = OffSetX + (PosHeader * deltax) + MargenT;
	Yi = 0;
	GBUFF_PutText_xy( str , Xi , Yi ); // title's main screen

	// hide tabs on the left of the main screen 
	Xi = OffSetX;		
	Yi = HeaderH;
	
	for (short i = 0; PosHeader>i; i++)
	{
		GBUFF_Set_xy(Xi , Yi);
		GBUFF_LineTo(Xi + 4 , Yi - HeaderH);  // 4 to left slope 
		Xi += deltax; 
		GBUFF_LineTo(Xi + 2 , Yi - HeaderH);	// 2 without line  
	}
	
	// hide tabs on the rigth of the main screen 
	Xi = OffSetX + (PosHeader * deltax) + tw ; 
	
	for (short i = (PosHeader+1); i < NScreens; i++)
	{
		GBUFF_Set_xy(Xi + 2 , Yi - HeaderH);	// 2 without line
		Xi += deltax; 
		GBUFF_LineTo(Xi , Yi - HeaderH);	
		GBUFF_LineTo(Xi + 4 , Yi);				// 4 to rigth slope  
	}
	
	// lines of the main screens
	Xi = OffSetX;
	
	GBUFF_Set_xy(Xi - OffSetX , Yi);
	GBUFF_LineTo(Xi + (PosHeader * deltax), Yi);
	GBUFF_LineTo(Xi + (PosHeader * deltax) + 4 , Yi - HeaderH);	// 4 to slope left
	GBUFF_LineTo(Xi + (PosHeader * deltax) + tw  , Yi - HeaderH); 
	GBUFF_LineTo(Xi + (PosHeader * deltax) + tw + 4 , Yi); 		// 4 to slope rigth
	GBUFF_LineTo(HeaderW , Yi);
} // fin draw header andrea 