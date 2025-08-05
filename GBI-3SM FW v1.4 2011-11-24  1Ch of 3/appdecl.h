//FUNCTION PROTOTYPES
//==============================================================================
//SYSTEM AND SUPPORT FUNCTIONS
//==============================================================================
//BUTTONS
void ReadButtons(void);
int GetPressedButtons(void);
//BUZZER
void Beep(uint16_t freq, uint8_t time);
void PollBuzzer(void);
//TIMER
void wait (int);
//REAL TIME CLOCK
int RTC_SetSeconds(uint32_t sec);
int RTC_GetSeconds(uint32_t * sec);
//GRAPHIC FUNCTIONS
unsigned char Draw_ECG(int val, int Start_Trace);
void GLCD_SetOrientation(uint8_t reverse);
//ACQUISITION
void ACQ_Stop(void);
void ACQ_Init(char mode);
uint8_t * GetRecBuff(void);
//POWER
int ReadPowFailStatus (void);
//CONFIGURATION
int FLASH_WriteBuff(void * dest, void * src, int len);
//SUPPORT
//void itoa(char * str, uint32_t val); Not necessary. Declare in AppScreens.c
//==============================================================================
//APPLICATION GLOBAL VARIABLES AND CONSTANTS
//==============================================================================
#include <time.h>
//TYPE DEFINITIONS
//Configuration Structure
typedef struct _cfg cfg;
struct _cfg
	{int cf_mode;//Mode =>	0: Holter; 1: High_Res
	 int cf_dcode;//Duration Code => 0: 24hr; 1: 48hr; 2: 72hr; 3: 10min; 4: 1hr; ... 10: free; 
	 int cf_dtime;//Duration Time => value
	 int cf_dunit;//Duration Unit => 0: Hours; 1: Minues
	 int cf_lang;//Language => 0: english; 1: spanish; 2: portuguese
	 int cf_pm;//PaceMaker Detection => 0: Disabled; 1: Enabled
	 int cf_lcdc;//LCD Contrast Level => 0: 0 percent; 20: 100 percent
	 int cf_lowbat;//Low Battery => 0: Baterry Ok; 1: Low Battery Condition 
	 int cf_SerialNum;//Device Serail Number 
	 char cf_HWVersion[4];//Device Hardware Version 
	 char cf_FWVersion[4];//Device Firmware Version 
	 int cf_Manufact_Day;//Manufacturing date: Day 
	 int cf_Manufact_Month;//Manufacturing date: Month 
	 int cf_Manufact_Year;//Manufacturing date: Year 
	 tm cf_RecordInit;// Date and time of the beginning of the recording expresed in sec 
	};
//------------------------------------------------------------------------------
//CONFIGURATION PARAMETERS
//Mode
#define MO_HOLTER	0
#define MO_HIGH_RES	1
#define MO_TWA		2
#define MO_HOLTER_PM	3
#define MO_HIGH_RES_PM	4
//Duration Code
#define DC_24HR	0
#define DC_48HR 1
#define DC_72HR	2
#define DC_10MI	3
#define	DC_60MI	4
//Language  - Do Not Change ! (Array indexes)
#define ENGLISH 0
#define SPANISH 1
#define PORTUGUESE 2
#define NLANGUAGE 3 //Number of languages supported
//signal information 
#define HEADER_LENGTH (1024*3)
#define FREC_HO 256
#define FREC_HR 1000
#define BytesPerSample_Ho 1
#define BytesPerSample_HR 2
#define MaxLengthECG 500 //MB, RecordTime*ChannelsNumber*SamplingRate*Bytes/Sa/Ch
//==============================================================================
//STATE CONSTANTS
#define N_Screens 8	// Number of Screens in main menu 
#define PATID 10
#define CH1	20
#define CH2	30
#define	CH3	40
#define	SETTINGS 50
#define	DATE_TIME 60
#define START 70
#define	ABOUT 80
#define HOLTER 90
#define HIGH_RES 100
//ERROR CONSTANTS
#define ES1 1
//State Variable Error: State value not allowed => non existing screen
//TIMER CONSTANTS
#define FIVESECS 500
#define HO24HR 24*60*60  //24hr expressed in seconds
#define HO48HR 48*60*60  //24hr expressed in seconds
#define HO72HR 72*60*60  //24hr expressed in seconds
#define HR01MI 1*60		//1 minute expressed in seconds
#define HR02MI 2*60		//2 minutes expressed in seconds
#define HR05MI 5*60		//5 minutes expressed in seconds
#define HR10MI 10*60	//10 minutes expressed in seconds
#define HR60MI 60*60	//60 minutes expressed in seconds
//SECTOR OF EVENT CONSTANTS 
#define DataLength 		1 // data of 4 Bytes (uint32_t), define the possition in the vector "ArrayOfEvent"  
#define KeySector 		0*DataLength//indicates the presence of a valid sector of events 
#define RealTime		KeySector+(2*DataLength) //sec. from the start of the recording to the sector of events   
#define StarPoint_PAE	KeySector+(3*DataLength) //time[sec]  
#define StarPoint_Vb	KeySector+(4*DataLength) 
#define StarPoint_Vccio	KeySector+(5*DataLength) 
#define StarPoint_Vcore	KeySector+(6*DataLength) 
#define StarPoint_Vref	KeySector+(7*DataLength) 
#define StarPoint_PM  	KeySector+(25*DataLength)
//STRING LENGTH CONSTANTS
#define LStr 15
#define ID_LENGTH 10
#define NAME_LENGTH 32
//BUTTONS CONSTANTS
#define BT_LEFT		(1<<1)
#define BT_RIGHT	(1<<2)
#define BT_OK		(1<<5)
#define BT_ALL_BT (BT_LEFT | BT_RIGHT | BT_OK)
#define BT_BOUNCE_TOUT	5
//=====================================================================
