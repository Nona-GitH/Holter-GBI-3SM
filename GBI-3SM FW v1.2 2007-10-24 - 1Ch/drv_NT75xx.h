

//****** BUFFERING
#define GLCD_NON_BUFF
//#define GLCD_BUFFERED

//****** GRAPH LCD MAP OPTION
//#define GLCD_BUS
#define GLCD_IO

//****** GRAPH LCD GRAL CONFIG

#define GLCD_RST_BIT	4
#define GLCD_FS_BIT		5

#define GLCD_RST_PORT	GLCD_CTRL_PORT
#define GLCD_FS_PORT	GLCD_CTRL_PORT

//****** GRAPH LCD CONFIG FOR IO
#ifdef GLCD_IO
#define DIS_CS (1<<9)
#define DIS_RW (1<<21)
#define DIS_E (1<<22)
#define DIS_A0 (1<<23)
#define DIS_BUS_SH 24
#define DIS_BUS_MASK (0x000000FF << DIS_BUS_SH)
#define DIS_MASK (DIS_CS | DIS_RW | DIS_E | DIS_A0 | DIS_BUS_MASK)
#endif

//****** GRAPH LCD CONFIG FOR BUS
#ifdef GLCD_BUS
#define GLCD_DATA_ADD	0xFF04
#define GLCD_COMM_ADD	0xFF05
#endif


//****** GRAPH LCD SCREEN CONFIG
#define SCREEN_WITH		128
#define SCREEN_HEIGTH	64


uint8_t GLCD_Init(void);
void GLCD_FillScr(uint8_t data);
void GLCD_SetContrast(uint8_t val);
void GLCD_SetOrientation(uint8_t reverse);

