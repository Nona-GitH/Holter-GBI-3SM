

#define BUFF_WITH		128
#define BUFF_HEIGTH		64

#define LCD_WITH		127
#define LCD_HEIGTH		63

//TEXT & BMP MODES
#define WM_SOURCE_NEG	0x80
#define WM_SOURCE_POS	0x00
#define WM_OP_EQU		0x00
#define WM_OP_OR		0x01
#define WM_OP_AND		0x02
#define WM_OP_XOR		0x03

//TEXT ALIGNMENT
#define TA_V_TOP		0x00
#define TA_V_MID		0x01
#define TA_V_BOT		0x02
#define TA_H_RIGTH		0x00
#define TA_H_MID		0x10
#define TA_H_LEFT 		0x20

void GBUFF_ClrScr(void);
void GBUFF_FillScr(uint8_t data);
void GBUFF_IniPutBmp(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void GBUFF_PutBmp(const uint8_t *bmp, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void GBUFF_PutWin32Bmp(const uint8_t *bmp, uint16_t lx, uint16_t ly);
int8_t GBUFF_PutText_xy(char *str, uint16_t x, uint16_t y);
void GBUFF_PutText_xy_2(char *str, uint16_t lx, uint16_t ly);
void GBUFF_SetFont(const uint8_t * pFont);
void GBUFF_SetWriteMode(uint8_t mode);
void GBUFF_FillRec(uint8_t pat, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void GBUFF_SetTextAlign(uint8_t align);
void GBUFF_SetTextLimits(uint16_t x0, uint16_t x1);

void GBUFF_CopyToDisplay(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void GBUFF_ActDisplay(void);
void GBUFF_RefDisplay(void);
void GBUFF_SetAllModif(void);

void GBUFF_SetNumberScreens(int Num);


//Drawing Functions
void GBUFF_SetPixel(uint8_t lx, uint8_t ly);
void GBUFF_Set_xy(uint16_t sx, uint16_t sy);
void GBUFF_LineTo(int lx, int ly);
void GBUFF_RectTo(uint8_t lx, uint8_t ly);
void GBUFF_DrawHeader(char *str, int PosHeader); 

//Test Screens
void Test_ScreenNum(char *str, char *val1, char *val2, char *val3);
//void Test_ScreenNum(char *str, char *val);
void Test_Screen2Str(char *str1, char *str2);
void Test_Screen1Str(char *str);
