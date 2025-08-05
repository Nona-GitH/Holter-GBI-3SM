#include <inttypes.h>
#include <string.h>
#include "efs.h"
#include <gbuff.h>
//#include <buttons.h>
#include <appdecl.h>
#include <screendecl.h>

/*#include <stdio.h>
#include <stdlib.h>
*/

#define RAMFUNC __attribute__ ((long_call, section (".fastrun")))

//External Variable Declaration ----------------------------------------------------------
extern uint32_t tick;
extern int16_t graphSample[];

//External Constant Declaration  ---------------------------------------------------------
#define REC_BUFF_LEN (512*3*10)  // 15K en total, cada canal aporta 5K para el buffer datos adquiridos
#define ACQ_MODE_8B_20UV_256SPS 0
#define ACQ_MODE_16B_05UV_1000SPS 1
#define ACQ_MODE_16B_05UV_256SPS 2
//Note: already defined in Main.c. Improve clearliness

//========================================================================================
// Structure of Parameters to be kept and retrieved after Power Up
//----------------------------------------------------------------------------------------
//typedef struct _cfg cfg; Defined in appdecl.h file
cfg Actual_Config, Temp_Config;
//Flash programming
#define FLASH_PAGE_SIZE 256
#define FLASH_START 0x00100000
#define FLASH_SIZE	(256*1024)
#define FLASH_END	(FLASH_START+FLASH_SIZE-1)
#define FLASH_CFG	(FLASH_START+FLASH_SIZE-FLASH_PAGE_SIZE)
//Configuration Area is placed at the Flash End. Size: FLASH_PAGE_SIZE

//Define Pointer to Configuration Parameters in FLASH
cfg * pFlash_var = (cfg *)(FLASH_END + 1 - FLASH_PAGE_SIZE);//casting of pointer
//========================================================================================

EmbeddedFileSystem efs;
EmbeddedFile file;

//header of the file 
char header_template[HEADER_LENGTH] = {
#include "Header.c"
};
char header[HEADER_LENGTH]={};
char *pheader, *phTemp;

//Variable Declaration for Application Module 
int State, Error_Type, Buttons, New_Trace;

//Setting Information
int Lang, Mode,Dur_Code, PM_Det, LCD_Contrast, Low_Bat;
unsigned char PMDetect=0;  // PacemakerDetect is disabled
unsigned char PMChannel=0; // Channel 1 for pacemaker detection  

//Holter Recorder Information 
int Device_SerailN, Device_Manufact_Day, Device_Manufact_Month, Device_Manufact_Year;
char Device_HWV[4], Device_FWV[4];

// Patient Information
char id_str[ID_LENGTH], temp_id_str[ID_LENGTH]={};
char su_str[NAME_LENGTH], na_str[NAME_LENGTH];
unsigned char *p_id, New_ID=0;

// Aditional Information in Header
char True[LStr]="1", False[LStr]="0";
char ID_Stored[LStr], Study_Processed[LStr], ECG_Stored[LStr], FreeSpace_SD[LStr];
unsigned char StudyProcessed=0, ECGStored=0;
uint16_t FreeSpaceSD=0;

// Patien Activate Event (PAE), PaceMarker (PM) and Vbat Information
#define block 			REC_BUFF_LEN 
#define sector 			512	//Bytes 
#define Time 			23	//seconds between write a sector of events on SD
#define channels 		3	//numbers of channels for acquisition  
uint32_t nSamples=0, InitSeconds=0, EndSeconds=0, ActSeconds=0, EventSeconds=0, TimeinSector=0, BatteryState=0;
uint32_t ArrayOfEvent[128]; // 128 data of 4 Bytes each one = 1 sector (512 Bytes)
uint32_t PM_Event = StarPoint_PM;
unsigned char nBlocks=0, cBlocks=0; 

uint16_t  ECGlength; 
uint32_t Wait_End, Wait_End2, Wait_StartRecord;
uint32_t Remaining_Time, Next_tick_Check, RT_Seconds=0, RT_Seconds_Old=0, TimeRecorded=0;
uint32_t scnds=0, NL_Timer=0; //Variables for testing the RTC
unsigned char Refresh_LCD=0, Timer_Active=0, Timer_Active2=0, Timer_StartRecord=0, StartRecording=0;
unsigned char Down_Screen=0, New_Second=0, New_Event=0;
unsigned char Record_Ended=1, Study_Finished=0, Update_FAT=0;
unsigned char PatID_Change, ID_Param;
unsigned char Date_Time_Change=0, Date_Time_Set=0, DT_Param=0;
unsigned char Settings_Change=0, Settings_Set=0, SET_Param=0;
unsigned char Event_List=0;
unsigned char SD_Param=0, ESD_Param=0, UpDate_LCD=0, CheckFS=0;
uint8_t * signalBuff;

//=======================================================================================
// CONFIGURATION FUNCTIONS
//---------------------------------------------------------------------------------------
//  Function Name       : Copy_Config Arrays
//  Object              : Copy the Source Config Array to the Destine Config Array
//  Input Parameters    : Confi Array Addresses
//  Output Parameters   : none. The Destine Config Array becomes modified
//---------------------------------------------------------------------------------------
void Copy_Config_Arrays(cfg * Dest, cfg * Source)
{	
	(*Dest).cf_mode= (*Source).cf_mode;
	(*Dest).cf_dcode= (*Source).cf_dcode;
	(*Dest).cf_dtime= (*Source).cf_dtime;
	(*Dest).cf_dunit= (*Source).cf_dunit;
	(*Dest).cf_lang= (*Source).cf_lang;
	(*Dest).cf_pm= (*Source).cf_pm;
	(*Dest).cf_lcdc= (*Source).cf_lcdc;
	(*Dest).cf_lowbat= (*Source).cf_lowbat;
	(*Dest).cf_SerialNum= (*Source).cf_SerialNum;
	(*Dest).cf_Manufact_Day= (*Source).cf_Manufact_Day;
	(*Dest).cf_Manufact_Month= (*Source).cf_Manufact_Month;
	(*Dest).cf_Manufact_Year= (*Source).cf_Manufact_Year;
	(*Dest).cf_RecordInit= (*Source).cf_RecordInit;
	for (unsigned char i=0; (*Source).cf_HWVersion[i]!=0; i++)
		{ (*Dest).cf_HWVersion[i]= (*Source).cf_HWVersion[i]; }
	for (unsigned char i=0; (*Source).cf_FWVersion[i]!=0; i++)
		{ (*Dest).cf_FWVersion[i]= (*Source).cf_FWVersion[i]; }
}
//---------------------------------------------------------------------------------------
//  Function Name       : Check_Config Array
//  Object              : to check the Consistency of a Config Array
//  Input Parameters    : Config Array Address
//  Output Parameters   : none. The Config Array member values may become modified
//---------------------------------------------------------------------------------------
void Check_Config (cfg *pCF)
{	
	if (((*pCF).cf_mode!=MO_HOLTER) && ((*pCF).cf_mode!=MO_HIGH_RES))
		if ((*pCF).cf_mode!=MO_HOLTER_PM)
			(*pCF).cf_mode=MO_HOLTER; //Holter mode
	
	if ((((*pCF).cf_mode==MO_HOLTER)||((*pCF).cf_mode==MO_HOLTER_PM)) && 
		(((*pCF).cf_dcode!=DC_24HR) && ((*pCF).cf_dcode!=DC_48HR) && ((*pCF).cf_dcode!=DC_72HR)))
			(*pCF).cf_dcode=DC_24HR; //Holter 24 hours
	
	else if (((*pCF).cf_mode==MO_HIGH_RES) && (((*pCF).cf_dcode!=DC_10MI) && ((*pCF).cf_dcode!=DC_60MI)))
		(*pCF).cf_dcode=DC_10MI; //High-Res 10 min

	if (((*pCF).cf_lang)<0 || ((*pCF).cf_lang>NLANGUAGE-1))
			(*pCF).cf_lang=0;//English
	
	if (((*pCF).cf_pm!=0) && ((*pCF).cf_pm!=1))
			(*pCF).cf_pm=0;//PM Detection Disabled	
	
	if (((*pCF).cf_lcdc<0) || ((*pCF).cf_lcdc>20))
			(*pCF).cf_lcdc=10;//mid_point contrast. Not currently used

	if (((*pCF).cf_lowbat!=0) && ((*pCF).cf_lowbat!=1))
			(*pCF).cf_lowbat=0;//Battery OK
	
	if (((*pCF).cf_SerialNum<157030100) || ((*pCF).cf_SerialNum>159129999))
			(*pCF).cf_SerialNum=0;//incorrect serial number   

	char HW[4]="1.0";//last version 
	char FW[4]="1.2";//last version 
	for (unsigned char i=0; i<4; i++)
	{	if ((*pCF).cf_HWVersion[i]!=HW[i]) { (*pCF).cf_HWVersion[i]=HW[i]; }
		if ((*pCF).cf_FWVersion[i]!=FW[i]) { (*pCF).cf_FWVersion[i]=FW[i]; }
	}
		
	if (((*pCF).cf_Manufact_Day<1) || ((*pCF).cf_Manufact_Day>31))
			(*pCF).cf_Manufact_Day=0;//incorrect day 
	
	if (((*pCF).cf_Manufact_Month<1) || ((*pCF).cf_Manufact_Month>12))
			(*pCF).cf_Manufact_Month=0;//incorrect month 
	
	if (((*pCF).cf_Manufact_Year<2007) || ((*pCF).cf_Manufact_Year>2038))
			(*pCF).cf_Manufact_Year=0;//incorrect year 
	
	// verification of date and time of beginning study 
	tm aux = (*pCF).cf_RecordInit;
	Check_Date_Time(&aux);
	
	/*//verificacion de RecordInit
	Test_Screen("check config");
	Test_ScreenNum("dia", aux.tm_mday);
	Test_ScreenNum("mes", aux.tm_mon+1);
	Test_ScreenNum("año", aux.tm_year+1900);
	char rtstr[8];
	RTime_to_Ascii(rtstr, &aux);
	Test_Screen(rtstr);*/
}
//=======================================================================================
// PROCESSOR TIMER FUNCTIONS
//---------------------------------------------------------------------------------------
//  Function Name       : Start_Delay
//  Object              : to set the value of the gobal variable Wait_End as tick+Delay
//  Input Parameters    : Delay value, expressed in tenths of second
//  Output Parameters   : none
//---------------------------------------------------------------------------------------
void Start_Delay(int Delay)
{
	Wait_End= tick + Delay;
}
//---------------------------------------------------------------------------------------
//  Function Name       : Start_Delay2
//  Object              : to set the value of the gobal variable Wait_End2 as tick+Delay
//  Input Parameters    : Delay value, expressed in tenths of second
//  Output Parameters   : none
//---------------------------------------------------------------------------------------
void Start_Delay2(int Delay)
{
	Wait_End2= tick + Delay;
}
//---------------------------------------------------------------------------------------
//  Function Name       : Delay To Start Record
//  Object              : to set the value of the gobal variable Wait_StartRecord as tick+Delay
//  Input Parameters    : Delay value, expressed in tenths of second
//  Output Parameters   : none
//---------------------------------------------------------------------------------------
void DelayToStartRecord(int Delay)
{
	Wait_StartRecord= tick + Delay;
	Timer_StartRecord= 1;
	Set_Remaining_Time (HR05MI); // 5 minutes expressed in seconds
}
//---------------------------------------------------------------------------------------
//  Function Name       : Set_Remaining_Time
//  Object              : Initialize Down_Counter of Record Duration, expressed in seconds.
// 						  Synchronize Record Duration with Timer Tics
//  Input Parameters    : Record Duration (expressed in seconds)
//  Output Parameters   : none. Only global variables modified.
//---------------------------------------------------------------------------------------
void Set_Remaining_Time (uint32_t Record_Duration)
{
	Record_Ended=1;//disables modification of Remaining_Time in background
	Remaining_Time= Record_Duration;
	Next_tick_Check= tick + 100;
	Update_FAT=0;
	Record_Ended=0;
}
//---------------------------------------------------------------------------------------
//  Function Name       : Get_Remaining_Time
//  Object              : Updates Down_Counter of Record Duration, expressed in seconds.
// 						  Synchronize Record Duration with Timer Ticks
//  Input Parameters    : none. Only global variables
//  Output Parameters   : none. Only global variables modified.
//---------------------------------------------------------------------------------------
//NOTE: THIS FUNCTION WAS PASSED TO THE TICK TIMER INTERRUPT ROUTINE TO AVOID COUNTIN
//ERRORS DUE TO PROCESSOR STARVATION
//
//=======================================================================================
// REAL TIME CLOCK FUNCTIONS
//---------------------------------------------------------------------------------------
tm Actual_Date_Time, Temp_Date_Time, Event_Date_Time;
//TYPE tm (defined in time.h)
//tm {
//	int tm_sec;                 /* seconds after the minute - [0,59] */
//	int tm_min;                 /* minutes after the hour - [0,59] */
//	int tm_hour;                /* hours since midnight - [0,23] */
//	int tm_mday;                /* day of the month - [1,31] */
//	int tm_mon;                 /* months since January - [0,11] */
//	int tm_year;                /* years since 1900 *///
//	int tm_wday;                /* days since Sunday - [0,6] */
//	int tm_yday;                /* days since January 1 - [0,365] */
//	int tm_isdst;               /* daylight savings time flag */
//};
//---------------------------------------------------------------------------------------
//  Function Name       : Initialize Date Time
//  Object              : Initialize a Date Time Array with a particular Date-Time
//  Input Parameters    : Date_Time Array Address
//  Output Parameters   : None. The Date_Time Array becomes modified
//---------------------------------------------------------------------------------------
void Init_Date_Time (tm * DT)
{
	(*DT).tm_sec= 00;
	(*DT).tm_min= 00;
	(*DT).tm_hour= 00;
	(*DT).tm_mday= 31;
	(*DT).tm_mon= 11; //December
	(*DT).tm_year= 106; //2006
	(*DT).tm_wday= 0;
}
//---------------------------------------------------------------------------------------
//  Function Name       : Get_Date_Time
//  Object              : Loads a Date_Time Array with the current Date Time obtained
//						  from the function gmtimer_r applied to the RTC seconds picked up
//						  from the HW RTClock. The info involves year, month, day, weekday,
//						  hour, min and sec
//  Input Parameters    : Date_Time Arrau Address
//  Output Parameters   : The Actual_Date_time array becomes updated.
//---------------------------------------------------------------------------------------
void Get_Date_Time (tm * pDT)
{	
	uint32_t seconds;
	//IMPORTANT: the RTC_GetSeconds function stalls the processor when acquisition is active
	//It MUST BE FIXED
	while (RTC_GetSeconds(&seconds)!=0);
	gmtime_r(&seconds, pDT);
}
//---------------------------------------------------------------------------------------
//  Function Name       : Set_Date_Time
//  Object              : Updates the HW RTClock seconds counter with the informaton provided
//						  from the mktime function applied to a Date_Time Array passed as input.
//  Input Parameters    : Date_Time Arrau Address
//  Output Parameters   : The HW RTClock seconds counter becomes updated
//---------------------------------------------------------------------------------------
void Set_Date_Time (tm * pDT)
{
	uint32_t seconds;
	seconds= mktime(pDT);
	RTC_SetSeconds(seconds);
}
//---------------------------------------------------------------------------------------
//  Function Name       : Copy_RTime_Arrays
//  Object              : Copy the Source Real Time Array to the Destine Real Time Array
//  Input Parameters    : Date_Time Array Addresses
//  Output Parameters   : none. The Destine Array becomes modified
//---------------------------------------------------------------------------------------
void Copy_RTime_Arrays(tm * Dest, tm * Source)
{
	(*Dest).tm_sec= (*Source).tm_sec;
	(*Dest).tm_min= (*Source).tm_min;
	(*Dest).tm_hour= (*Source).tm_hour;
	(*Dest).tm_mday= (*Source).tm_mday;
	(*Dest).tm_mon= (*Source).tm_mon;
	(*Dest).tm_year= (*Source).tm_year;
	(*Dest).tm_wday= (*Source).tm_wday;
}
//---------------------------------------------------------------------------------------
//  Function Name       : Check__Date_Time
//  Object              : to check the consistency of a Date Time array
//  Input Parameters    : Address of the Date_Time Structure
//  Output Parameters   : none. The Date_Time array become modified
//						  The RT Second count as well
//---------------------------------------------------------------------------------------
void Check_Date_Time (tm * pDT)
{	
	if (((*pDT).tm_mon<0) || ((*pDT).tm_mon>11))
			(*pDT).tm_mon=0;

	if (((*pDT).tm_mday<1) || ((*pDT).tm_mday>31))
			(*pDT).tm_mday=1;

	if (((*pDT).tm_year<107) || ((*pDT).tm_year>138))
			(*pDT).tm_year=70;

	if (((*pDT).tm_hour)<0 || ((*pDT).tm_hour>23))
			(*pDT).tm_hour=0;

	if (((*pDT).tm_min)<0 || ((*pDT).tm_min>59))
			(*pDT).tm_min=0;

	if (((*pDT).tm_sec<0) || ((*pDT).tm_sec>59))
			(*pDT).tm_sec=0;	
}
//=====END OF REAL TIME CLOCK FUNCTIONS==================================================
//---------------------------------------------------------------------------------------
//  Function Name       : Capture_Event
//  Object              : Captures the relative time at which the Patient Event was triggered
// 						  The event is added to the list
//  Input Parameters    : none
//  Output Parameters   : none
//---------------------------------------------------------------------------------------
void Capture_Event(uint32_t sec)
{	
	EventSeconds = sec - InitSeconds; // SECONDS BETWEEN THE EVENT AND THE START OF STUDY
	if (!Event_List)
	{	ArrayOfEvent[StarPoint_PAE] = EventSeconds;  
		Event_List=1;
	}
	Copy_RTime_Arrays(&Event_Date_Time, &Actual_Date_Time);
	EventSeconds = 0;
}

//===== HEADER FUNCTIONS ================================================================
//*--------------------------------------------------------------------------------------
//* Function Name       : String_Copy
//* Object              : to copy strings. Size of Source string must be smaller
//*						  than the Destination String one
//* Input Parameters    : pointers to strings
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Copy_Strings (char * pD, char * pS, int Source_Size)
{
	unsigned char I;
	for (I=0; (I<Source_Size)&&(*pS!=0); I++)
		{	*pD++= *pS++;	}
	*pD= 0;
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Get Patient's Information 
//* Object              : Extract all the information storage in the header of file
//* Input Parameters    : pointer to header_buffer (all header information),
//* Output Parameters   : pointer to ID string,
//*						  pointer to patient's name,
//*						  pointer to patient's surname,
//*						  pointer to ECG_Stored
//*						  pointer to Study_Processed,
//*						  pointer to Free Space on SD 
//*--------------------------------------------------------------------------------------
void Get_PatInfo (char *pID, char *pNa, char *pSur, char *pECGS, char *pPS, char *pFS, char *buffer)
{
	unsigned char h, i, Located;
	int j, k;
	char TitlesGPI [6][25] =
	{	//Patient Info messages 0-2
		"<ID>", "<Name>", "<Surname>", 
	
		//Aditional Info messages 3-6 	
		"<ProcessedStudy>", "<ECGStored>", "<FreeSpaceSD>"
	};
	
	char aux[HEADER_LENGTH], *ps; //create auxiliary vector and string pointer
	//make string pointer to point to input buffer
	ps=buffer;
	//load the auxiliary vector with the content of the buffer
	for (j=0; j<HEADER_LENGTH;j++)
		{ aux[j]=*ps++; }
 	
	j=0; h=0;
	while ((j<HEADER_LENGTH)&&(h<6))
	{	if (*buffer==TitlesGPI[h][0])
		{	Located=1;
			i=0;k=j;
			while ((TitlesGPI[h][i]!=0)&&(Located)) // find title
			{	if (aux[k]==TitlesGPI[h][i]) { i++; k++; }
				else { Located=0; }
			}
			if (Located)
			{	switch (h)
				{	case 0:    // 0x3C = "<"
						while (aux[k]!=0x3C) { *pID++= aux[k++]; } //get patent's ID  
						*pID=0;
						break;
					case 1:
						while (aux[k]!=0x3C) { *pNa++= aux[k++]; } //get patent's Name 
						*pNa=0;
						break;
					case 2:
						while (aux[k]!=0x3C) { *pSur++= aux[k++]; } //get patent's Surname 
						*pSur=0;
						break;
					case 3:
						while (aux[k]!=0x3C) { *pPS++= aux[k++]; } //get the boolean varialbe ProcessedStudy
						*pPS=0;
						break;
					case 4:
						while (aux[k]!=0x3C) { *pECGS++= aux[k++]; } //get the boolean varialbe ECGStored
						*pECGS=0;
						break;
					case 5:
						while (aux[k]!=0x3C) { *pFS++= aux[k++]; } //get the free space disponible in the SD
						*pFS=0;
						break;
				}
				h++;
			}
		}
		*buffer++; j++;
		Located=0;
	}
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Insert Patient ID 
//* Object              : Insert Patient's Identification in the header of the file 
//* Input Parameters    : pointer to ID string,
//*						  pointer to ID_Stored,
//*						  pointer to Study_Processed,
//*						  pointer to ECG_Stored,
//*						  pointer to header_buffer (all header information),
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Insert_PatID (char *pID, char *pIDS, char *pPS, char *pECGS, char *buffer)
{	
	unsigned char h, i, Located=0;
	int j, k, Pos;
	
	char TitlesIPI [4][25] = { "<ID>", "<IDStoredByRecorder>", "<ProcessedStudy>", "<ECGStored>"	};

	char aux[HEADER_LENGTH], recipient[HEADER_LENGTH], *ps; //create auxiliary vectors and string pointer
	//make string pointer to point to input buffer
	ps=buffer;
	//load the auxiliary vectors with the content of the buffer
	for (j=0; j<HEADER_LENGTH;j++)
	{	aux[j]=*ps++;
		recipient[j]=aux[j];
	}
	
	j=0; h=0;
	while ((j<HEADER_LENGTH)&&(h<4))
	{	if (recipient[j]==TitlesIPI[h][0])
		{	Located=1;
			i=0;k=j;
			while ((TitlesIPI[h][i]!=0)&&(Located)) // find title
			{	if (recipient[k]==TitlesIPI[h][i]) { i++; k++; }
				else { Located=0; }
			}
			if (Located)
			{	Pos = k; 
				switch (h)	// 0x3C = "<"
				{	case 0://insert patent's ID  
						while (*pID!=0) { aux[k++]= *pID++; } 
						break;
					case 1: //insert the boolean varialbe IDStoredByRecorder
						while (*pIDS!=0) { aux[k++]= *pIDS++; }  
						break;
					case 2: // insert the boolean varialbe ProcessedStudy
						while (*pPS!=0) { aux[k++]= *pPS++; }  
						break;
					case 3: // insert the boolean varialbe ECGStored
						while (*pECGS!=0) { aux[k++]= *pECGS++; }  
						break;
				}
				while (recipient[Pos]!=0x3C) {Pos++;} // elimino contenido previo 
				while (k<HEADER_LENGTH) { aux[k++]=recipient[Pos++]; } //load the rest of the recipient contein 
				for (k=0; k<HEADER_LENGTH;k++) { recipient[k]=aux[k]; } //reconstruct recipient
				h++;
			}
		}
		recipient[j++];
	}
	//recipient buffer was filled in. Update the input buffer with its contents
	for (j=0; j<HEADER_LENGTH;j++)
		{*buffer++=recipient[j];}
}	
//*--------------------------------------------------------------------------------------
//* Function Name       : Insert Device Information 
//* Object              : Insert Device Information in the header of the file 
//* Input Parameters    : pointer to header_buffer (all header information),
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Insert_DeviceInfo (char *buffer)
{	
	unsigned char h, i, s, Located=0;
	int j, k, Pos, PosM;
	
	char TitlesIDI [5][25] = {"<Model>", "<Serial>", "<ManufacturingDate>", "<Hardware>", "<Firmware>"};
	char Subtitles [3][25] = {"<Day>", "<Month>", "<Year>"};
	char Model[8] = "GBI-3SM"; // model of Holter Recorder
	
	char aux[HEADER_LENGTH], recipient[HEADER_LENGTH], *ps; //create auxiliary vectors and string pointer
	//make string pointer to point to input buffer
	ps=buffer;
	//load the auxiliary vectors with the content of the buffer
	for (j=0; j<HEADER_LENGTH;j++)
	{	aux[j]=*ps++;
		recipient[j]=aux[j];
	}
	
	char SN[10], DMD[3], DMM[3], DMY[5]; 
	itoa(SN,Device_SerailN);//converts the serial number to string
	itoa(DMD,Device_Manufact_Day);//converts the Manufacturing Day to string
	itoa(DMM,Device_Manufact_Month);//converts the Manufacturing Month to string
	itoa(DMY,Device_Manufact_Year);//converts the Manufacturing Month to string
	
	j=0; h=0;
	while ((j<HEADER_LENGTH)&&(h<5))
	{	if (recipient[j]==TitlesIDI[h][0])
		{	Located=1;
			i=0;k=j;
			while ((TitlesIDI[h][i]!=0)&&(Located)) // find title
			{	if (recipient[k]==TitlesIDI[h][i]) { i++; k++; }
				else { Located=0; }
			}
			if (Located)
			{	Pos = k; i=0; 
				switch (h)
				{	case 0://insert the Serial Number 
						while (Model[i]!=0) { aux[k++]= Model[i++]; }  
						break;
					case 1://insert the Serial Number 
						while (SN[i]!=0) { aux[k++]= SN[i++]; }  
						break;
					case 2: //inserts the Manufacturing Date //================================================================ 
						{	PosM=k; s=0;
							while ((PosM<HEADER_LENGTH)&&(s<3))
							{	if (recipient[PosM]==Subtitles[s][0])
								{	Located=1;
									i=0;k=PosM;
									while ((Subtitles[s][i]!=0)&&(Located)) // find subtitle
									{	if (recipient[k]==Subtitles[s][i]) { i++; k++; }
										else { Located=0; }
									}
									if (Located)
									{	Pos = k; i=0; 
										switch (s)
										{	case 0://inserts the day of manufacturing
												while (DMD[i]!=0) { aux[k++]= DMD[i++]; }  
												break;
											case 1: //inserts the month of manufacturing
												while (DMM[i]!=0) { aux[k++]= DMM[i++]; }  
												break;
											case 2: // inserts the year of manufacturing
												while (DMY[i]!=0) { aux[k++]= DMY[i++]; }  
												break;
										}
										while (recipient[Pos]!=0x3C) {Pos++;} // elimino contenido previo 
										while (k<HEADER_LENGTH) { aux[k++]=recipient[Pos++]; } //load the rest of the recipient contein 
										for (k=0; k<HEADER_LENGTH;k++) { recipient[k]=aux[k]; } //reconstruct recipient
										s++;
									}
								}
								recipient[PosM++];
							}
						}	
						break; //end of the procedure to insert the Manufacturing Date =======================================
					case 3: // insert the Hardware Version 
						while (Device_HWV[i]!=0) { aux[k++]= Device_HWV[i++]; }  
						break;
					case 4: // insert the Firmware Version 
						while (Device_FWV[i]!=0) { aux[k++]= Device_FWV[i++]; }  
						break;
				}
				while (recipient[Pos]!=0x3C) {Pos++;} // elimino contenido previo 
				while (k<HEADER_LENGTH) { aux[k++]=recipient[Pos++]; } //load the rest of the recipient contein 
				for (k=0; k<HEADER_LENGTH;k++) { recipient[k]=aux[k]; } //reconstruct recipient
				h++;
			}
		}
		recipient[j++];
	}
	//recipient buffer was filled in. Update the input buffer with its contents
	for (j=0; j<HEADER_LENGTH;j++)
		{*buffer++=recipient[j];}
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Insert Study Information 
//* Object              : Insert Study Information in the header of the file 
//* Input Parameters    : pointer to posicion of Star Point of ECG signal 
//*						  pointer to posicion of KeySector Word in Sector 
//*						  pointer to posicion of RealTime [sec] in Sector 
//*						  pointer to posicion of PAE [sec] in Sector 
//*						  pointer to posicion of Vbat [mV] in Sector 
//*						  pointer to posicion of Pacemaker Event [SampleNumber] in Sector 
//*						  pointer to header_buffer (all header information),
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Insert_SectorInfo (char *pSig, char *pKS, char *pRT, char *pPAE, char *pVbat, char *pPM, char *buffer)
{	
	unsigned char h, i, Located=0;
	int j, k, Pos;
	
	char TitlesISI [6][25]	= {"<StartPointSignal>", "<KeySector>", "<RealTime>", "<StartPointPAE>", 
							   "<StartPointVbat>", "<StartPointPM>"};
	
	char aux[HEADER_LENGTH], recipient[HEADER_LENGTH], *ps; //create auxiliary vectors and string pointer
	//make string pointer to point to input buffer
	ps=buffer;
	//load the auxiliary vectors with the content of the buffer
	for (j=0; j<HEADER_LENGTH;j++)
	{	aux[j]=*ps++;
		recipient[j]=aux[j];
	}						   

	j=0; h=0;
	while ((j<HEADER_LENGTH)&&(h<6))
	{	if (recipient[j]==TitlesISI[h][0])
		{	Located=1;
			i=0;k=j;
			while ((TitlesISI[h][i]!=0)&&(Located)) // find title
			{	if (recipient[k]==TitlesISI[h][i]) { i++; k++; }
				else { Located=0; }
			}
			if (Located)
			{	Pos = k; i=0; 
				switch (h)
				{	case 0: // Star point of signal [bytes]
						while (*pSig!=0) { aux[k++]= *pSig++; }  
						break;
					case 1: // position of the word that indicates a valid sector of events 
						while (*pKS!=0) { aux[k++]= *pKS++; }  
						break;
					case 2: // position of the time [sec] between the start of study and the actual sector of Event 
						while (*pRT!=0) { aux[k++]= *pRT++; }  
						break;
					case 3: // Star point of PAE in ArrayOfEvent 
						while (*pPAE!=0) { aux[k++]= *pPAE++; }  
						break;
					case 4: // Star point of level of Vbat [mV] in ArrayOfEvent
						while (*pVbat!=0) { aux[k++]= *pVbat++; }  
						break;
					case 5: // Star point of Pacemaker Event in ArrayOfEvent 
						while (*pPM!=0) { aux[k++]= *pPM++; }  
						break;
				}
				while (recipient[Pos]!=0x3C) {Pos++;} // elimino contenido previo 
				while (k<HEADER_LENGTH) { aux[k++]=recipient[Pos++]; } //load the rest of the recipient contein 
				for (k=0; k<HEADER_LENGTH;k++) { recipient[k]=aux[k]; } //reconstruct recipient
				h++;
			}
		}
		recipient[j++];
	}
	//recipient buffer was filled in. Update the input buffer with its contents
	for (j=0; j<HEADER_LENGTH;j++)
		{*buffer++=recipient[j];}
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Insert Study Information 
//* Object              : Insert Study Information in the header of the file 
//* Input Parameters    : pointer to Mode of Study selected, 
//*						  pointer to Study Actual Date and Time
//*						  pointer to header_buffer (all header information),
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Insert_StudyInfo (char *pSM, tm *pDT, char *buffer)
{	
	unsigned char h, i, s, Located=0;
	int j, k, Pos, PosM;
	
	char TitlesISI [5][25]	= {"<StudyMode>", "<Second>", "<Minute>", "<Hour>", "<StudyDate>"};
	char Subtitles [3][25] = {"<Day>", "<Month>", "<Year>"};
	
	char aux[HEADER_LENGTH], recipient[HEADER_LENGTH], *ps; //create auxiliary vectors and string pointer
	//make string pointer to point to input buffer
	ps=buffer;
	//load the auxiliary vectors with the content of the buffer
	for (j=0; j<HEADER_LENGTH;j++)
	{	aux[j]=*ps++;
		recipient[j]=aux[j];
	}
	
	//Actual Date
	char ADT_DAY[3];	itoa(ADT_DAY,  (*pDT).tm_mday); 
	char ADT_MONTH[3];	itoa(ADT_MONTH,(*pDT).tm_mon+1);
	char ADT_YEAR[5];	itoa(ADT_YEAR, (*pDT).tm_year+1900);
	//Actual Time 
	char ADT_Hs[3];	itoa(ADT_Hs,  (*pDT).tm_hour);
	char ADT_Min[3];	itoa(ADT_Min, (*pDT).tm_min);
	char ADT_Sec[3];	itoa(ADT_Sec, (*pDT).tm_sec);
	
	j=0; h=0;
	while ((j<HEADER_LENGTH)&&(h<5))
	{	if (recipient[j]==TitlesISI[h][0])
		{	Located=1;
			i=0;k=j;
			while ((TitlesISI[h][i]!=0)&&(Located)) // find title
			{	if (recipient[k]==TitlesISI[h][i]) { i++; k++; }
				else { Located=0; }
			}
			if (Located)
			{	Pos = k; i=0; 
				switch (h)
				{	case 0: // inserts StudyMode  
						while (*pSM!=0) { aux[k++]= *pSM++; }  
						break;
					case 1: // inserts the seconds of beginning of the study  
						while (ADT_Sec[i]!=0) { aux[k++]= ADT_Sec[i++]; }  
						break;
					case 2: // inserts the minutes of beginning of the study  
						while (ADT_Min[i]!=0) { aux[k++]= ADT_Min[i++]; }  
						break;
					case 3: // inserts the hour of beginning of the study  
						while (ADT_Hs[i]!=0) { aux[k++]= ADT_Hs[i++]; }  
						break;
					case 4: // inserts the Date of beginning of the study  //================================================= 
						{	PosM=k; s=0;
							while ((PosM<HEADER_LENGTH)&&(s<3))
							{	if (recipient[PosM]==Subtitles[s][0])
								{	Located=1;
									i=0;k=PosM;
									while ((Subtitles[s][i]!=0)&&(Located)) // find title
									{	if (recipient[k]==Subtitles[s][i]) { i++; k++; }
										else { Located=0; }
									}
									if (Located)
									{	Pos = k; i=0; 
										switch (s)
										{	case 0://inserts the day of manufacturing
												while (ADT_DAY[i]!=0) { aux[k++]= ADT_DAY[i++]; }  
												break;
											case 1: //inserts the month of manufacturing
												while (ADT_MONTH[i]!=0) { aux[k++]= ADT_MONTH[i++]; }  
												break;
											case 2: // inserts the year of manufacturing
												while (ADT_YEAR[i]!=0) { aux[k++]= ADT_YEAR[i++]; }  
												break;
										}
										while (recipient[Pos]!=0x3C) {Pos++;} // elimino contenido previo 
										while (k<HEADER_LENGTH) { aux[k++]=recipient[Pos++]; } //load the rest of the recipient contein 
										for (k=0; k<HEADER_LENGTH;k++) { recipient[k]=aux[k]; } //reconstruct recipient
										s++;
									}
								}
								recipient[PosM++];
							}
						}	
						break; //============================================================================
				}
				while (recipient[Pos]!=0x3C) {Pos++;} // elimino contenido previo 
				while (k<HEADER_LENGTH) {aux[k++]=recipient[Pos++];} //load the rest of the recipient contein 
				for (k=0; k<HEADER_LENGTH;k++) {recipient[k]=aux[k];} //reconstruct recipient
				h++;
			}
		}
		recipient[j++];
	}
	//recipient buffer was filled in. Update the input buffer with its contents
	for (j=0; j<HEADER_LENGTH;j++)
		{*buffer++=recipient[j];}
}	
//*--------------------------------------------------------------------------------------
//* Function Name       : Insert Signal Information 
//* Object              : Insert information about the sign generated in the process of acquisition
//* Input Parameters    : pointer to header_buffer (all header information),
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Insert_SignalInfo(char *pST,char *pFS,char *pQST,char *pBxS,char *pDynR,char *pNSect, char *pCh, char *pPSSD, char *buffer)
{	
	unsigned char h, i, Located=0;
	int j, k, Pos;
	
	char TitlesISigI[9][25] = {"<FileFormat>","<StoredType>","<Fs>","<qStep>","<ChannelsNumber>",
								"<BytesPerSample>","<DynamicRange>","<PageSizeSD>","<EventsPeriodSD>"};
	char FileFormat[4]="Raw";
	
	char aux[HEADER_LENGTH], recipient[HEADER_LENGTH], *ps; //create auxiliary vectors and string pointer
	//make string pointer to point to input buffer
	ps=buffer;
	//load the auxiliary vectors with the content of the buffer
	for (j=0; j<HEADER_LENGTH;j++)
	{	aux[j]=*ps++;
		recipient[j]=aux[j];
	}
		
	j=0; h=0;
	while ((j<HEADER_LENGTH)&&(h<9))
	{	if (recipient[j]==TitlesISigI[h][0])
		{	Located=1;
			i=0;k=j;
			while ((TitlesISigI[h][i]!=0)&&(Located)) // find title
			{	if (recipient[k]==TitlesISigI[h][i]) { i++; k++; }
				else { Located=0; }
			}
			if (Located)
			{	Pos = k; i=0; 
				switch (h)
				{	case 0: // FileFormat for compatibility with old recorder 
						while (FileFormat[i]!=0) { aux[k++]= FileFormat[i++]; }  
						break;
					case 1: // StoredType, type of data stored   
						while (*pST!=0) { aux[k++]= *pST++; }  
						break;
					case 2: // frecuency of sample
						while (*pFS!=0) { aux[k++]= *pFS++; }  
						break;
					case 3: // the resolution in the amplitud of signal  
						while (*pQST!=0) { aux[k++]= *pQST++; }  
						break;
					case 4: // Channels Number 
						while (*pCh!=0) { aux[k++]= *pCh++; }  
						break;
					case 5: // number of bytes in the StoredType
						while (*pBxS!=0) { aux[k++]= *pBxS++; }  
						break;
					case 6: // dynamic range of the signal
						while (*pDynR!=0) { aux[k++]= *pDynR++; }  
						break;
					case 7: // Number of bytes per sector = Page Size on SD 
						while (*pPSSD!=0) { aux[k++]= *pPSSD++; }  
						break;
					case 8: // sectors used to stored signal data vs sectors used for PM/PAE data 
						while (*pNSect!=0) { aux[k++]= *pNSect++; }  
						break;
				}
				while (recipient[Pos]!=0x3C) {Pos++;} // elimino contenido previo 
				while (k<HEADER_LENGTH) { aux[k++]=recipient[Pos++]; } //load the rest of the recipient contein 
				for (k=0; k<HEADER_LENGTH;k++) { recipient[k]=aux[k]; } //reconstruct recipient
				h++;
			}
		}
		recipient[j++];
	}
	//recipient buffer was filled in. Update the input buffer with its contents
	for (j=0; j<HEADER_LENGTH;j++)
		{*buffer++=recipient[j];}
}	
//*--------------------------------------------------------------------------------------
//* Function Name       : Insert Recording End Information 
//* Object              : Insert information at the end of the study in the file header  
//* Input Parameters    : pointer to the boolean variable Study_Processed, 
//*						  pointer to Mode of Study selected, 
//*						  pointer to header_buffer (all header information),
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Insert_RecordingEndInfo (char *pTR, char *pSN, char *buffer)
{	
	unsigned char h, i, Located=0;
	int j, k, Pos;
	
	char TitlesREI[2][25] = { "<TimeRecorded>", "<SamplesNumber>" };
	
	char aux[HEADER_LENGTH], recipient[HEADER_LENGTH], *ps; //create auxiliary vectors and string pointer
	//make string pointer to point to input buffer
	ps=buffer;
	//load the auxiliary vectors with the content of the buffer
	for (j=0; j<HEADER_LENGTH;j++)
	{	aux[j]=*ps++;
		recipient[j]=aux[j];
	}
	
	j=0; h=0;
	while ((j<HEADER_LENGTH)&&(h<2))
	{	if (recipient[j]==TitlesREI[h][0])
		{	Located=1;
			i=0;k=j;
			while ((TitlesREI[h][i]!=0)&&(Located)) // find title
			{	if (recipient[k]==TitlesREI[h][i]) { i++; k++; }
				else { Located=0; }
			}
			if (Located)
			{	Pos = k; i=0; 
				switch (h)
				{	case 0: // insert study's the recorded time  
						while (*pTR!=0) { aux[k++]= *pTR++; }  
						break;
					case 1: // insert the number of samples in the record
						while (*pSN!=0) { aux[k++]= *pSN++; }  
						break;
				}
				while (k<HEADER_LENGTH) { aux[k++]=recipient[Pos++]; } //load the rest of the recipient contein 
				for (k=0; k<HEADER_LENGTH;k++) { recipient[k]=aux[k]; } //reconstruct recipient
				h++;
			}
		}
		recipient[j++];
	}
	//recipient buffer was filled in. Update the input buffer with its contents
	for (j=0; j<HEADER_LENGTH;j++)
		{*buffer++=recipient[j];}
}	
//---------------------------------------------------------------------------------------
//  Function Name       : Patient_ID_Modification
//  Object              : to set the Actual Patient ID
//  Input Parameters    : none.
//  Output Parameters   : none. The real Patient ID may become modified
//---------------------------------------------------------------------------------------
void PatID_Modif (void)
{	
	if (Refresh_LCD)
	{	PatID_Param_Screen();
		Refresh_LCD= 0;
	}
	Buttons = GetPressedButtons();
	if (Buttons & BT_LEFT)
	{	if (ID_Param!=0) ID_Param= (ID_Param - 1) % 13;
		else ID_Param=12;
		Refresh_LCD= 1;
	}
	else if (Buttons & BT_RIGHT)
	{	ID_Param= (ID_Param + 1) % 13;
		Refresh_LCD= 1;
	}
	else if (Buttons & BT_OK)
	{	if (ID_Param== 11) //Enter Option
		{	Copy_Strings(id_str, temp_id_str, ID_LENGTH);
			
			//assign to header the content of header_template 
			pheader = header; 
			phTemp =header_template;
			for (int i=0; i<HEADER_LENGTH; i++) 
				*pheader++ = *phTemp++;
			
			for (unsigned char i=0; True[i]!=0 ;i++)	
				ID_Stored[i]=True[i]; 
				
			//Delete old name and surname 
			na_str[0]=0; su_str[0]=0;
			
			//If the file exists, delet it 
			if (file_fopen(&file, &efs.myFs,"ecg3sm.dat", 'w') != 0)
			{	rmfile(&efs.myFs,"ecg3sm.dat");
				fs_umount( &efs.myFs );
				if (file_fopen(&file, &efs.myFs,"ecg3sm.dat", 'r') == 0)
				{FS_Error2_Screen(); for(;;);}
			}
		}
		if ((ID_Param==10) || (ID_Param==11)) //Cancel or Enter Options
		{	ID_Param=10;
			State= PATID;
			PatID_Change=0;
			Refresh_LCD=1;
		}
		else //((ID_Param!=10) && (ID_Param!=11)) => ID_Param points
			 //to "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" or "Back"
		{	if (New_ID<(ID_LENGTH-1)) //  load only 9 digits for the ID of the patient
			{	switch (ID_Param)
				{	case 0:
						*p_id++= '0';	*p_id=0;New_ID++;
						break;
					case 1:
						*p_id++= '1';	*p_id=0;New_ID++;
						break;
					case 2:
						*p_id++= '2';	*p_id=0;New_ID++;
						break;
					case 3:
						*p_id++= '3';	*p_id=0;New_ID++;
						break;
					case 4:
						*p_id++= '4';	*p_id=0;New_ID++;
						break;
					case 5:
						*p_id++= '5';	*p_id=0;New_ID++;
						break;
					case 6:
						*p_id++= '6';	*p_id=0;New_ID++;
						break;
					case 7:
						*p_id++= '7';	*p_id=0;New_ID++;
						break;
					case 8:
						*p_id++= '8';	*p_id=0;New_ID++;
						break;
					case 9:
						*p_id++= '9';	*p_id=0;New_ID++;
						break;
				}
			}
			if ((ID_Param==12)&&(New_ID>0)) //Back Option
			{	*(--p_id)= 0;
				New_ID--;
			}
			State= PATID;
			PatID_Change=1;
			Refresh_LCD=1;
		}
	}
}
//===== FIN HEADER FUNCTIONS ================================================================

//---------------------------------------------------------------------------------------
//  Function Name       : Date_Time_Modification
//  Object              : to set the Actual Date Time
//  Input Parameters    : none.
//  Output Parameters   : none. The Actual_Date_Time Structure may become modified
//						  The RT Second count as well
//---------------------------------------------------------------------------------------
void Date_Time_Modif (void)
{
	if (!Date_Time_Set)
	{	if (Refresh_LCD)
		{	Date_Time_Param_Screen();
			Refresh_LCD= 0;
		}
		Buttons = GetPressedButtons();
		if (Buttons & BT_LEFT)
		{	if (DT_Param!=0) DT_Param= (DT_Param - 1) % 8;
			else DT_Param=7;
			Refresh_LCD= 1;
		}
		else if (Buttons & BT_RIGHT)
		{	DT_Param= (DT_Param + 1) % 8;
			Refresh_LCD= 1;
		}
		else if (Buttons & BT_OK)
		{	if (DT_Param== 7)
			{	Copy_RTime_Arrays(&Actual_Date_Time, &Temp_Date_Time);
				Set_Date_Time(&Actual_Date_Time);
			}
			if ((DT_Param==6) || (DT_Param==7))
			{	DT_Param=0;
				State= DATE_TIME;
				Date_Time_Change=0;
				Date_Time_Set=0;
				Refresh_LCD=1;
			}
			else //((DT_Param!=6) && (DT_Param!=7)) => DT_Param points
				 //to Month (0) , Day (1) , Year (2), Hour (3), Minute (4) or Second (5)
			{	State= DATE_TIME;
				Date_Time_Change=1;
				Date_Time_Set=1;
				Refresh_LCD=1;
			}
		}
	}
	else //Date_Time_Set
	{	if (Refresh_LCD)
		{	Date_Time_Data_Screen();
			Refresh_LCD= 0;
		}
		Buttons = GetPressedButtons();
		//DT_Param=0	int tm_mon;		/* months since January - [0,11] */
		//DT_Param=1	int tm_mday;	/* day of the month - [1,31] */
		//DT_Param=2	int tm_year;	/* years since 1900 *///
		//DT_Param=3	int tm_hour;	/* hours since midnight - [0,23] */
		//DT_Param=4	int tm_min;		/* minutes after the hour - [0,59] */
		//DT_Param=5	int tm_sec;		/* seconds after the minute - [0,59] */
		//No DT_Param	int tm_wday;	/* days since Sunday - [0,6] */
		if (Buttons & BT_LEFT)
		{	switch (DT_Param)
			{	case 0:
					if (Temp_Date_Time.tm_mon>0) Temp_Date_Time.tm_mon--;
					else Temp_Date_Time.tm_mon=11;
					break;
				case 1:
					if (Temp_Date_Time.tm_mday>1) Temp_Date_Time.tm_mday--;
					else Temp_Date_Time.tm_mday=31;
					break;
				case 2:
					if (Temp_Date_Time.tm_year>107) Temp_Date_Time.tm_year--;
					else Temp_Date_Time.tm_year=107;
					break;
				case 3:
					if (Temp_Date_Time.tm_hour>0) Temp_Date_Time.tm_hour--;
					else Temp_Date_Time.tm_hour=23;
					break;
				case 4:
					if (Temp_Date_Time.tm_min>0) Temp_Date_Time.tm_min--;
					else Temp_Date_Time.tm_min=59;
					break;
				case 5:
					if (Temp_Date_Time.tm_sec>0) Temp_Date_Time.tm_sec--;
					else Temp_Date_Time.tm_sec=59;	
					break;
			}
			Refresh_LCD= 1;
		}
		else if (Buttons & BT_RIGHT)
		{	switch (DT_Param)
			{	case 0:
					if (Temp_Date_Time.tm_mon<11) Temp_Date_Time.tm_mon++;
					else Temp_Date_Time.tm_mon=0;
					break;
				case 1:
					if (Temp_Date_Time.tm_mday<31) Temp_Date_Time.tm_mday++;
					else Temp_Date_Time.tm_mday=1;
					break;
				case 2:
					if (Temp_Date_Time.tm_year<140) Temp_Date_Time.tm_year++;
					else Temp_Date_Time.tm_year=140;
					break;
				case 3:
					if (Temp_Date_Time.tm_hour<23) Temp_Date_Time.tm_hour++;
					else Temp_Date_Time.tm_hour=0;
					break;
				case 4:
					if (Temp_Date_Time.tm_min<59) Temp_Date_Time.tm_min++;
					else Temp_Date_Time.tm_min=0;
					break;
				case 5:
					if (Temp_Date_Time.tm_sec<59) Temp_Date_Time.tm_sec++;
					else Temp_Date_Time.tm_sec=0;	
					break;
			}
			Refresh_LCD= 1;
		}
		else if (Buttons & BT_OK)
		{	State= DATE_TIME;
			Date_Time_Change=1;
			Date_Time_Set=0;
			Refresh_LCD=1;
		}
	}
}

//---------------------------------------------------------------------------------------
//  Function Name       : Settings_Modification
//  Object              : to set the Configuration Parameters
//  Input Parameters    : none.
//  Output Parameters   : none. The Configuration Structure may become modified
//---------------------------------------------------------------------------------------
void Settings_Modif (void)
{
	if (!Settings_Set)
	{	if (Refresh_LCD)
		{	Settings_Param_Screen();
			Refresh_LCD= 0;
		}
		Buttons = GetPressedButtons();
		if (Buttons & BT_LEFT)
		{	if (SET_Param!=0) SET_Param= (SET_Param - 1) % 5;
			else SET_Param=4;
			Refresh_LCD= 1;
		}
		else if (Buttons & BT_RIGHT)
		{	SET_Param= (SET_Param + 1) % 5;
			Refresh_LCD= 1;
		}
		else if (Buttons & BT_OK)
		{	if (SET_Param== 4)
			{	Copy_Config_Arrays(&Actual_Config, &Temp_Config);
				FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));					
			}
			if ((SET_Param==3) || (SET_Param==4))
			{	//CANCEL or ENTER rewrites the dynamic configuration variables with
				//correct info
				Mode= Actual_Config.cf_mode;
				Lang= Actual_Config.cf_lang;
				Dur_Code= Actual_Config.cf_dcode;
				//following two configuration parameters not used for the time being
				PM_Det= Actual_Config.cf_pm;
				LCD_Contrast= Actual_Config.cf_lcdc;
				//Resume Initial Screen
				SET_Param=0;
				State= SETTINGS;
				Settings_Change=0;
				Settings_Set=0;
				Refresh_LCD=1;
			}
			else //((SET_Param!=3) && (SET_Param!=4)) => SET_Param points
				 //to Mode (0) , Duration (1) , Language (2), Cancel (3), Enter (4)
			{	State= SETTINGS;
				Settings_Change=1;
				Settings_Set=1;
				Refresh_LCD=1;
			}
		}
	}
	else //Settings_Set
	{	if (Refresh_LCD)
		{	Settings_Data_Screen();
			Refresh_LCD= 0;
		}
		Buttons = GetPressedButtons();
		// cf_mode;//Mode =>	0: Holter (MO_HOLTER) 
		//						1: High_Res (MO_HIGH_RES)
		//						3: Holter+PM (MO_HOLTER_PM)
 		//						4: High_Res+PM (MO_HIGH_RES_PM)
		// cf_dcode;//Duration Code => 	0: 24hr (DC_24HR); 1: 48hr (DC_48HR); 2: 72hr (DC_72HR);
		//								3: 10min (DC_10MI); 4: 1hr (DC_60MI); .. 10:free;
		// cf_dtime;//Duration Time => value
		// cf_dunit;//Duration Unit => 0: Hours; 1: Minues
		// cf_lang;//Language => 0: ENGLISH; 1: SPANISH; 2: PORTUGUESE
		// cf_pm;//PaceMaker Detection => 0: Disabled; 1: Enabled
		//int cf_lcdc;//LCD Contrast Level => 0: 0 percent; 20: 100 percent
		if (Buttons & BT_LEFT)
		{	switch (SET_Param)
			{	case 0:
					if (Temp_Config.cf_mode==MO_HIGH_RES)
					{	Temp_Config.cf_mode=MO_HOLTER;
						Temp_Config.cf_dcode=DC_24HR; 		}
					else if (Temp_Config.cf_mode==MO_HOLTER)
					/*{	Temp_Config.cf_mode=MO_HIGH_RES_PM;
						Temp_Config.cf_dcode=DC_10MI;		}
					else if (Temp_Config.cf_mode==MO_HIGH_RES_PM)*/
					{	Temp_Config.cf_mode=MO_HOLTER_PM;
						Temp_Config.cf_dcode=DC_24HR;		}
					else if (Temp_Config.cf_mode==MO_HOLTER_PM)
					{	Temp_Config.cf_mode=MO_HIGH_RES;
						Temp_Config.cf_dcode=DC_10MI;		}
					break;
				case 1:
					//Check High_Res case
					//if (((Temp_Config.cf_mode==MO_HIGH_RES)||(Temp_Config.cf_mode==MO_HIGH_RES_PM))&&(Temp_Config.cf_dcode==DC_10MI))
					//else if (((Temp_Config.cf_mode==MO_HIGH_RES)||(Temp_Config.cf_mode==MO_HIGH_RES_PM))&&(Temp_Config.cf_dcode==DC_60MI))
					if ((Temp_Config.cf_mode==MO_HIGH_RES)&&(Temp_Config.cf_dcode==DC_10MI))
						Temp_Config.cf_dcode=DC_60MI;
					else if ((Temp_Config.cf_mode==MO_HIGH_RES)&&(Temp_Config.cf_dcode==DC_60MI))
						Temp_Config.cf_dcode=DC_10MI;
					//Check Holter case
					if (((Temp_Config.cf_mode==MO_HOLTER)||(Temp_Config.cf_mode==MO_HOLTER_PM))&&(Temp_Config.cf_dcode==DC_24HR))
						Temp_Config.cf_dcode=DC_48HR;
					else if (((Temp_Config.cf_mode==MO_HOLTER)||(Temp_Config.cf_mode==MO_HOLTER_PM))&&(Temp_Config.cf_dcode==DC_48HR))
						Temp_Config.cf_dcode=DC_72HR;
					else if (((Temp_Config.cf_mode==MO_HOLTER)||(Temp_Config.cf_mode==MO_HOLTER_PM))&&(Temp_Config.cf_dcode==DC_72HR))
						Temp_Config.cf_dcode=DC_24HR;
					break;
				case 2:
					if (Temp_Config.cf_lang>0) Temp_Config.cf_lang--;
					else Temp_Config.cf_lang=2;
					Lang= Temp_Config.cf_lang;//updates display language temporarily
					break;
			}
			Refresh_LCD= 1;
		}
		else if (Buttons & BT_RIGHT)
		{	switch (SET_Param)
			{	case 0:
					if (Temp_Config.cf_mode==MO_HIGH_RES)
					{	Temp_Config.cf_mode=MO_HOLTER_PM;
						Temp_Config.cf_dcode=DC_24HR; 		}
					else if (Temp_Config.cf_mode==MO_HOLTER_PM)
					/*{	Temp_Config.cf_mode=MO_HIGH_RES_PM;
						Temp_Config.cf_dcode=DC_10MI;		}
					else if (Temp_Config.cf_mode==MO_HIGH_RES_PM)*/
					{	Temp_Config.cf_mode=MO_HOLTER;
						Temp_Config.cf_dcode=DC_24HR;		}
					else if (Temp_Config.cf_mode==MO_HOLTER)
					{	Temp_Config.cf_mode=MO_HIGH_RES;
						Temp_Config.cf_dcode=DC_10MI;		}
					break;
				case 1:
					//Check High_Res case
					//if (((Temp_Config.cf_mode==MO_HIGH_RES)||(Temp_Config.cf_mode==MO_HIGH_RES_PM))&&(Temp_Config.cf_dcode==DC_10MI))
					//else if (((Temp_Config.cf_mode==MO_HIGH_RES)||(Temp_Config.cf_mode==MO_HIGH_RES_PM))&&(Temp_Config.cf_dcode==DC_60MI))
					if ((Temp_Config.cf_mode==MO_HIGH_RES)&&(Temp_Config.cf_dcode==DC_10MI))
						Temp_Config.cf_dcode=DC_60MI;
					else if ((Temp_Config.cf_mode==MO_HIGH_RES)&&(Temp_Config.cf_dcode==DC_60MI))
						Temp_Config.cf_dcode=DC_10MI;
					//Check Holter case
					if (((Temp_Config.cf_mode==MO_HOLTER)||(Temp_Config.cf_mode==MO_HOLTER_PM))&&(Temp_Config.cf_dcode==DC_24HR))
						Temp_Config.cf_dcode=DC_48HR;
					else if (((Temp_Config.cf_mode==MO_HOLTER)||(Temp_Config.cf_mode==MO_HOLTER_PM))&&(Temp_Config.cf_dcode==DC_48HR))
						Temp_Config.cf_dcode=DC_72HR;
					else if (((Temp_Config.cf_mode==MO_HOLTER)||(Temp_Config.cf_mode==MO_HOLTER_PM))&&(Temp_Config.cf_dcode==DC_72HR))
						Temp_Config.cf_dcode=DC_24HR;
					break;
				case 2:
					if (Temp_Config.cf_lang<2) Temp_Config.cf_lang++;
					else Temp_Config.cf_lang=0;
					Lang= Temp_Config.cf_lang;//updates display language temporarily
					break;
			}
			Refresh_LCD= 1;
		}
		else if (Buttons & BT_OK)
		{	State= SETTINGS;
			Settings_Change=1;
			Settings_Set=0;
			Refresh_LCD=1;
		}
	}
}
//---------------------------------------------------------------------------------------
//  Function Name       : START_RECORDING
//  Object              : start recording of ECG after 5 minutes of initiate the application 
//  Input Parameters    : none.
//  Output Parameters   : none.
//---------------------------------------------------------------------------------------
void START_RECORDING(void)
{
	State=START;
	StartRecording=1;
}
//---------------------------------------------------------------------------------------
//  Function Name       : Get Configuration
//  Object              : Retrieval of stored Configuration Information 
//  Input Parameters    : none.
//  Output Parameters   : none.
//---------------------------------------------------------------------------------------
void Get_Config(void)
{
	//Get Actual Config from Flash
	Actual_Config = *pFlash_var;
	
	/* Load the Holter Recorder information
	Actual_Config.cf_SerialNum=157080180;
	Actual_Config.cf_Manufact_Day=22;
	Actual_Config.cf_Manufact_Month=8;
	Actual_Config.cf_Manufact_Year=2007;
	char Device_HW[4]="1.0";
	// FW version 1.1 includes the handling of the header file in a dynamic way 
	// and the registration of PAE (Patient Activate Events)
	char Device_FW[4]="1.2";
	for (char i=0; i<4; i++)
	{	Actual_Config.cf_HWVersion[i]=Device_HW[i]; 
		Actual_Config.cf_FWVersion[i]=Device_FW[i]; 
	}
	/**/
	
	//Check the Actual_Config consistency
	Check_Config (&Actual_Config);

	//Rewrite the Config Structure Stored in Flash
	FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));
	
	//Set Start-Up configuration
	Mode= Actual_Config.cf_mode;
	Lang= Actual_Config.cf_lang;
	Dur_Code= Actual_Config.cf_dcode;
	PM_Det= Actual_Config.cf_pm;
	LCD_Contrast= Actual_Config.cf_lcdc;
	Low_Bat= Actual_Config.cf_lowbat;
	Device_SerailN= Actual_Config.cf_SerialNum;
	for (unsigned char i=0; i<4; i++)
	{	Device_HWV[i]= Actual_Config.cf_HWVersion[i];
		Device_FWV[i]= Actual_Config.cf_FWVersion[i];
	}
	Device_Manufact_Day= Actual_Config.cf_Manufact_Day;
	Device_Manufact_Month= Actual_Config.cf_Manufact_Month;
	Device_Manufact_Year= Actual_Config.cf_Manufact_Year;
}
//---------------------------------------------------------------------------------------
//  Function Name       : Application Initialization
//  Object              : to initialize the application after Power Up
//  Input Parameters    : none.
//  Output Parameters   : none.
//---------------------------------------------------------------------------------------
void appInit (void)
{
	//The initialization Code must be placed here
	
	//Inicializacion de los timers 
	Timer_Active= 0;
	Timer_Active2= 0;
	Timer_StartRecord=0;
	StartRecording=0;
	Record_Ended=1; //Avoids modification of Remaining Time in Background
	Study_Finished=0;
	
	//Fixed Initial Presentation
	Init_Screen();

	//Inicializacion del ventor de Eventos 
	for (unsigned char i=0; i<128; i++)
		ArrayOfEvent[i] = 0;
		
	//Checking of Previous Low Battery Condition
	if ((Low_Bat)&&(ReadVoltage(4)>1100)) //Former Low_Bat but new battery OK
	{	Low_Bat=0;
		Actual_Config.cf_lowbat= Low_Bat;
		FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));
	}

	//Code temporary removed due to problems with the RTC_GetSeconds
	//Get Actual_Date_Time from RT Clock
	Get_Date_Time(&Actual_Date_Time);
	//Check Actual_Date_Time consistency
	//Check_Date_Time(&Actual_Date_Time);
	//Rewrite the RT Clock the corrected information if necessary
	//Set_Date_Time(&Actual_Date_Time); 
	
	//Checking of File System
	FS_Check_Screen();
	if (efs_init(&efs, 0) != 0) {FS_Error1_Screen(); for(;;);} //if error => block
	else FS_OK_Screen();
	
	//checking of ECGMS.DAT file presence 
	//If exists => Show Patient Surname, Name & ID
	//If not => go on  
	if (file_fopen(&file, &efs.myFs, "ecg3sm.dat", 'r') == 0)
	{	file_read( &file, sizeof(header), header );
		file_fclose(&file);
		fs_flushFs( &(efs.myFs) );
		fs_umount( &efs.myFs );
		
		Get_PatInfo(id_str,na_str,su_str,ECG_Stored,Study_Processed,FreeSpace_SD,header);
		char i=0;
		
		FreeSpaceSD = atoi(FreeSpace_SD);
		
		//converts ECG_Stored string to a boolean variable 
		i=strMatch(ECG_Stored,False,1);
		if (i!=0) ECGStored=1;
		else ECGStored=0;
		
		//converts Study_Processed string to a boolean variable 
		i=strMatch(Study_Processed,False,1);
		if (i!=0) StudyProcessed=1;
		else StudyProcessed=0;
	}
	
	/* calculo espacio disponible en tarjeta 
	if (FreeSpaceSD<=0)
	{	uint32_t nSector = &efs.myCard.sectorCount;
		//uint32_t nClusters = (uint32_t) fat_countFreeClusters(&efs.myFs);
		//uint32_t nSector = (uint32_t) efs.myFs.volumeId.SectorsPerCluster;
		//FreeSpaceSD = (uint16_t) (nSector * 512 / (1024*1024)); //MBytes
		Test_Screen1Num("nSector",nSector);
	}*/
		
	if (!ECGStored) 
		DelayToStartRecord(HR05MI*100); // 100 times x 10ms/ciclo = 1 sec => Delay = 5 min 
	
	for (unsigned char i=0; False[i]!=0 ;i++)
	{	ID_Stored[i]=False[i]; 
		Study_Processed[i]=False[i]; 
		ECG_Stored[i]=False[i];
 	}
	
	//Start ECG Acquisition to show ECG on CH1, CH2 and CH3 screens
	ACQ_Init(ACQ_MODE_8B_20UV_256SPS);

	//First Screen must be Patient_Identification
	State = PATID;
	PatID_Change=0;
	Refresh_LCD = 1;
	SD_Param=0;
}
//---------------------------------------------------------------------------------------
//  Function Name       : Check Processed Study 
//  Object              : check if the study present in the memory cards was processed or not 
//  Input Parameters    : none.
//  Output Parameters   : none.
//---------------------------------------------------------------------------------------
void check_ProcessedStudy(void)
{	
	if (StudyProcessed) //the previous study was downloaded
	{	//checking of ECGSM.DAT file presence
		//if exists => remove it. If still exists => error message
		//if does not exist => go on
		
		if (file_fopen(&file, &efs.myFs,"ecg3sm.dat",'w') !=0)
		{	rmfile(&efs.myFs,"ecg3sm.dat");
			fs_umount( &efs.myFs );
			if (file_fopen(&file, &efs.myFs,"ecg3sm.dat",'r') ==0)
				{FS_Error2_Screen(); for(;;);}
		}
		
		//Delete ID, Name and Surname content
		id_str[0]=0; na_str[0]=0; su_str[0]=0;
		ECGStored=0;
		DelayToStartRecord(HR05MI*100);  // 100 times x 10ms/ciclo = 1 sec => Delay = 5 min 
	}
	else //the previous study was not downloaded yet
	{	Full_SD_Screen();
		Buttons = GetPressedButtons();
		if (Buttons & BT_LEFT)
		{	if (SD_Param!=0) SD_Param= 0;
			else SD_Param=0;
		}
		else if (Buttons & BT_RIGHT)
		{	if (SD_Param!=0) SD_Param= 1;
			else SD_Param=1;
		}
		else if (Buttons & BT_OK)
		{	if (SD_Param==0) //Cancel Option
			{	ChangeSD_Screen();
				for(;;);
			}
			else if (SD_Param== 1) //Continue Option
			{	//checking of ECGSM.DAT file presence
				//if exists => remove it. If still exists => error message
				//if does not exist => go on
				if (file_fopen(&file, &efs.myFs,"ecg3sm.dat",'w') !=0)
				{	rmfile(&efs.myFs,"ecg3sm.dat");
					fs_umount( &efs.myFs );
					if (file_fopen(&file, &efs.myFs,"ecg3sm.dat",'r') ==0)
						{FS_Error2_Screen(); for(;;);}
				}
				//Delete ID, Name and Surname content
				id_str[0]=0; na_str[0]=0; su_str[0]=0;
				ECGStored=0;
				DelayToStartRecord(HR05MI*100);  // 100 times x 10ms/ciclo = 1 sec => Delay = 5 min 
			}
		}
	}
}
//---------------------------------------------------------------------------------------
//  Function Name       : Check Free Space in SD
//  Object              : check Free Space disponible in memory cards 
//  Input Parameters    : none.
//  Output Parameters   : none.
//---------------------------------------------------------------------------------------
void Check_FreeSpace_SD(uint16_t ECGsize)
{
	if ((FreeSpaceSD > 0)&&(FreeSpaceSD <= ECGsize))
	{	if (FreeSpaceSD<4) Test_Screen1Str("cambie MC o libere");
		else if (FreeSpaceSD<22)  Test_Screen1Str("no"); //("HR 10 min");
		else if (FreeSpaceSD<65)  Test_Screen1Str("no"); //("HR 10min y 60min");
		else if (FreeSpaceSD<129) Test_Screen1Str("no"); //("HR:10'60'/Ho:24/TWA:24");
		else if (FreeSpaceSD<194) Test_Screen1Str("no"); //("HR:10'60'/Ho:24 48/TWA:24");
		else if (FreeSpaceSD<256) Test_Screen1Str("no"); //("HR:10'60'/Ho:24 48 72/TWA:24");
		else if (FreeSpaceSD<383) Test_Screen1Str("no"); //("HR:10'60'/Ho:24 48 72/TWA:24 48");
		else if (FreeSpaceSD<496) Test_Screen1Str("no"); //("HR:10'60'/Ho:24 48 72/TWA:24 48 72");
		else if (FreeSpaceSD<MaxLengthECG) Test_Screen1Str("no"); //("HR:10'60' 24/Ho:24 48 72/TWA:24 48 72");
	}
	else
	{	
		//Test_Screen("ENTRA BIEN");
		
		/*comienzo conteo de 5 minutos para empezar la grabacion, lo borro de cualquier otro lado */
		DelayToStartRecord(HR05MI*100); // 100 times x 10ms/ciclo = 1 sec => Delay = 5 min 
		
		State= DATE_TIME;
		Date_Time_Change=0; //to provide robustness. Date_Time Screen shows Actual Time
		Refresh_LCD= 1;
		CheckFS=0;
	}
	
	//Test_ScreenNum("CheckFS",CheckFS);
	
	Buttons = GetPressedButtons();
	if (CheckFS && (Buttons & BT_OK))
	{	State = SETTINGS;
		Settings_Change=0;
		Refresh_LCD = 1;
		CheckFS=0;
	}
}
//---------------------------------------------------------------------------------------
//  Function Name       : application
//  Object              : GBI-3SM Application entry point
//  Input Parameters    : none.
//  Output Parameters   : none.
//---------------------------------------------------------------------------------------
int application(void)
{	
	switch (State)
	{	case PATID:
			if (!PatID_Change)
			{	if (Refresh_LCD)
				{	PatID_Screen();
					Refresh_LCD= 0;
				}
				Buttons = GetPressedButtons();
				if (Buttons & BT_RIGHT)
				{	State= CH1;
					Refresh_LCD= 1;
				}
				else if (Buttons & BT_LEFT)
				{	State= PATID;
					PatID_Change= 0;
					Refresh_LCD= 1;
				}
				else if (Buttons & BT_OK)
				{	New_ID=0;
					Copy_Strings (temp_id_str, id_str, ID_LENGTH);//Shows the former ID
					p_id= temp_id_str;
					ID_Param=10;//Upon entering the Date_Time screen shows the CANCEL option
					State= PATID;
					PatID_Change= 1;
					Refresh_LCD= 1;
				}
			}
			else //PatID_Change
				PatID_Modif();
			break;	
		case CH1:
			if (Refresh_LCD)
			{	CH1_Screen();
				Refresh_LCD= 0;
				New_Trace= 1;
			}
			Refresh_LCD= Draw_ECG(graphSample[0],New_Trace);
			New_Trace=0;
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
			{	State= PATID;
				Refresh_LCD= 1;
			}
			else if (Buttons & BT_RIGHT)
			{	State= CH2;
				Refresh_LCD= 1;
			}
			else if ((Buttons & BT_OK) && (Mode == MO_HOLTER_PM))
			{	PMChannel = 0;
				CH1_Screen();
				ChannelSelected_Screen();
				Refresh_LCD = 1;
			}
			break;
		case CH2:
			if (Refresh_LCD)
			{	CH2_Screen();
				Refresh_LCD= 0;
				New_Trace= 1;
			}
			Refresh_LCD= Draw_ECG(graphSample[1],New_Trace);
			New_Trace=0;
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
			{	State= CH1;
				Refresh_LCD= 1;
			}
			else if (Buttons & BT_RIGHT)
			{	State= CH3;
				Refresh_LCD= 1;
			}
			else if ((Buttons & BT_OK) && (Mode == MO_HOLTER_PM))
			{	PMChannel = 1;
				CH2_Screen();
				ChannelSelected_Screen();
				Refresh_LCD = 1;
			}
			break;
		case CH3:
			if (Refresh_LCD)
			{	CH3_Screen();
				Refresh_LCD= 0;
				New_Trace= 1;
			}
			Refresh_LCD= Draw_ECG(graphSample[2],New_Trace);
			New_Trace=0;
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
			{	State= CH2;
				Refresh_LCD= 1;
			}
			else if (Buttons & BT_RIGHT)
			{	State= SETTINGS;
				Settings_Change=0;
				Refresh_LCD= 1;
			}	
			else if ((Buttons & BT_OK) && (Mode == MO_HOLTER_PM))
			{	PMChannel = 2;
				CH3_Screen();
				ChannelSelected_Screen();
				Refresh_LCD = 1;
			}
			break;
		case SETTINGS:
			if (!Settings_Change)
			{	if (Refresh_LCD)
				{	Settings_Screen();
					Refresh_LCD= 0;
				}
				Buttons = GetPressedButtons();
				if (Buttons & BT_LEFT)
				{	State= CH3;
					Refresh_LCD= 1;
				}
				else if (Buttons & BT_RIGHT)
				{	State= DATE_TIME;
					Date_Time_Change=0; //to provide robustness. Date_Time Screen shows Actual Time
					Refresh_LCD= 1;
				/*	 si se implementa Free Espace en SD se hace asi 
					//State= DATE_TIME;
					//Date_Time_Change=0; //to provide robustness. Date_Time Screen shows Actual Time
					//Refresh_LCD= 1;
					CheckFS=1;
				*/
				}
				else if (Buttons & BT_OK)
				{	Copy_Config_Arrays(&Temp_Config, &Actual_Config);
					SET_Param=3;//Upon entering the Date_Time screen shows the ENTER option
					State= SETTINGS;
					Settings_Change=1;
					Settings_Set=0;
					Refresh_LCD= 1;
				}
			}
			else //change Settings
				Settings_Modif();
			
			/* chequeo de free space en SD 
			if (CheckFS) 
			{	ECGlength = 1;
				if (Mode==MO_HOLTER)
				{	//State=HOLTER;
					if (Dur_Code==DC_24HR) TimeRecorded=HO24HR;
					else if (Dur_Code==DC_48HR) TimeRecorded=HO48HR;
					else if (Dur_Code==DC_72HR) TimeRecorded=HO72HR;
					else TimeRecorded=HO24HR;
					ECGlength +=  TimeRecorded*((channels*FREC_HR*BytesPerSample_HR)+(sector/40))/(1024*1024);//MBytes
				}
				else if (Mode==MO_HIGH_RES)
				{	//State=HIGH_RES;
					if (Dur_Code==DC_10MI) TimeRecorded=HR10MI;
					else if (Dur_Code==DC_60MI) TimeRecorded=HR60MI;
					else TimeRecorded=HR10MI;
					ECGlength +=  TimeRecorded*((channels*FREC_HR*BytesPerSample_HR)+(sector/40))/(1024*1024);//MBytes
				}
				
				
				//Test_ScreenNum("ECGlength",(uint32_t) ECGlength);	
				//Test_ScreenNum("FreeSpaceSD",FreeSpaceSD);	
				
				Check_FreeSpace_SD(ECGlength);
			}	*/
			break;
		case DATE_TIME:
			if (!Date_Time_Change)
			{	//------ change 26/04/2007
				/*Si RTC (Real Time Clock) tiene una lectura correcta y los segundos leidos 
				son diferentes a los almacenados en RT_Seconds_Old, se actualiza la pantalla 
				para mostrar el cambio de segundos. Esta verificacion de RT_Seconds_Old, se
				realiza cada 10ms,aprox 100 veces antes de que la pantalla necesite actualizarse
				Esto probablemente que el holter se clave repentinamente de forma inesperada.
				POr esto, se cambian las lineas y se actualiza la pantalla directamente cada 
				aprox 10ms * 25 = 250ms
				
				if (RTC_GetSeconds(&RT_Seconds)==0) 
					{
					if (RT_Seconds!=RT_Seconds_Old)
						{Refresh_LCD=1; RT_Seconds_Old=RT_Seconds;}
					}
				*/
				UpDate_LCD++;
				if(UpDate_LCD == 25)
				{	UpDate_LCD = 0;
					Refresh_LCD=1;
				}// end of change 26/04/2007
				if (Refresh_LCD)
				{	Get_Date_Time(&Actual_Date_Time); 
					Date_Time_Screen();
					Refresh_LCD= 0;
				}
				Buttons = GetPressedButtons();
				if (Buttons & BT_LEFT)
				{	State= SETTINGS;
					Settings_Change=0;
					Refresh_LCD=1;
				}
				else if (Buttons & BT_RIGHT)
				{	State= START;
					Refresh_LCD= 1;
				}
				else if (Buttons & BT_OK)
				{	Copy_RTime_Arrays(&Temp_Date_Time, &Actual_Date_Time);
					DT_Param=6;//Upon entering the Date_Time screen shows the ENTER option
					State= DATE_TIME;
					Date_Time_Change=1;
					Date_Time_Set=0;
					Refresh_LCD= 1;
				}
			}
			else //Date_Time_Change
				Date_Time_Modif();			
			break;
		case START: 
			UpDate_LCD++;
			if(UpDate_LCD == 25)
			{	UpDate_LCD = 0;
				Refresh_LCD=1;
			}
			if (Refresh_LCD)
			{	if (Mode != MO_HOLTER_PM)
					Start_Screen();
				else
					Start_Screen_PM();
				Refresh_LCD= 0;
			}
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
			{	State= DATE_TIME;
				Date_Time_Change=0; //to provide robustness. Date_Time Screen in presentation
				Refresh_LCD= 1;
			}
			else if (Buttons & BT_RIGHT)
			{	State= ABOUT;
				Refresh_LCD= 1;
			}
			else if ((Buttons & BT_OK)||(StartRecording))
			{	StartRecording=0; 
				Timer_StartRecord=0;
				
				Start2_Screen();
				//Stop current acquisition if any. Start right acquisition scheme
				ACQ_Stop();
				Event_List=0;
				
				//Update the information in the header of the file. 
				//If the file exist=> read it y write the updated header 
				//If not => create it and write the updated header 
				if (file_fopen(&file, &efs.myFs,"ecg3sm.dat", 'r')==0)
				{	file_read( &file, sizeof(header), header );
					file_fclose(&file);
					rmfile(&efs.myFs,"ecg3sm.dat");
					fs_umount( &efs.myFs );
					if (file_fopen(&file, &efs.myFs,"ecg3sm.dat", 'r') == 0)
						{FS_Error2_Screen(); for(;;);}
				}
				else
				{	//assign to header the content of header_template 
					pheader=header;
					phTemp = header_template;
					for (int i=0; i<HEADER_LENGTH; i++) 
						*pheader++=*phTemp++;
				}
				
				Insert_DeviceInfo(header);
				
//-------------corregido en version "GBI-3SM FW v1.2 2007-10-25 - 1Ch of 3 Sincro"				
				for (unsigned char i=0; True[i]!=0; i++) 
					ECG_Stored[i]=True[i];
				
				Insert_PatID (id_str, ID_Stored, Study_Processed, ECG_Stored, header);
//-------------------------------------------------------------------------------

				char SP_Signal[LStr];	itoa(SP_Signal,HEADER_LENGTH);
				char SP_KeySec[LStr];	itoa(SP_KeySec,KeySector);
				char SP_RealT[LStr];	itoa(SP_RealT,RealTime);
				char SP_PAE[LStr];		itoa(SP_PAE,StarPoint_PAE);
				char SP_Vbat[LStr];	itoa(SP_Vbat,StarPoint_Vb);
				char SP_PM[LStr];		itoa(SP_PM,StarPoint_PM);
				
				Insert_SectorInfo(SP_Signal, SP_KeySec, SP_RealT, SP_PAE, SP_Vbat, SP_PM, header);
				
				//Real_Time_Clock Testing
				Get_Date_Time (&Actual_Date_Time);
				Actual_Config.cf_RecordInit= Actual_Date_Time; 
				FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));
				
				scnds = mktime(&Actual_Date_Time);
				InitSeconds = scnds; //SECONDS AT THE BEGINNING OF THE RECORDING
				
//-------------corregido en version "GBI-3SM FW v1.2 2007-10-25 - 1Ch of 3 Sincro"				
/*				for (unsigned char i=0; True[i]!=0; i++) 
					ECG_Stored[i]=True[i];
				
				Insert_PatID (id_str, ID_Stored, Study_Processed, ECG_Stored, header);
*/
//-------------------------------------------------------------------------------
				
				
				if (Mode==MO_HOLTER)
				{	char StudyMode[LStr]="Holter";
					Insert_StudyInfo (StudyMode, &Actual_Date_Time, header);
				}
				else if (Mode==MO_HIGH_RES)
				{	char StudyMode[LStr]="High Res";
					Insert_StudyInfo (StudyMode, &Actual_Date_Time, header);
				}
//-------------corregido en version "GBI-3SM FW v1.2 2007-10-25 - 1Ch of 3 Sincro"				
/*				else if (Mode==MO_HOLTER_PM)
				{	PMDetect = 1;
					char StudyMode[LStr]="Holter + PM";
					Insert_StudyInfo (StudyMode, &Actual_Date_Time, header);
				}
*/
				else if (Mode==MO_HOLTER_PM)
				{	char StudyMode[LStr]="Holter + PM";
					Insert_StudyInfo (StudyMode, &Actual_Date_Time, header);
				}
//-------------------------------------------------------------------------------

				if ((Mode==MO_HOLTER)||(Mode==MO_HOLTER_PM))
				{	//nSamples = Time * channels * FREC_HO * BytesPerSample_Ho; 
					nBlocks = Time * channels * FREC_HO * BytesPerSample_Ho / block;//the events will be loaded in the file each nblocks  
					
					// ATENSION!!! SI CAMBIA nBlocks => DEBO CORREGIR MANUALMENTE RATE 
					//RATE = nBlocks*block/sector  lo pongo a mano para no aumentar la demora del comienzo de grabacion 
					char qStep[LStr]="20E-6",DynRange[LStr]="2.55E-3", RATE[LStr]="30", StoredType[LStr]="int8_t";
					char FS[LStr];		itoa(FS,FREC_HO);
					char BytexS[LStr];	itoa(BytexS,BytesPerSample_Ho);					
					char ChaNum[LStr];	itoa(ChaNum,channels);					
					char PageSD[LStr];	itoa(PageSD,sector);					
					
					Insert_SignalInfo(StoredType, FS, qStep, BytexS, DynRange, RATE, ChaNum, PageSD, header); 
					
					//Prepare New Status for Holter Recording Process
//-------------corregido en version "GBI-3SM FW v1.2 2007-10-25 - 1Ch of 3 Sincro"				
					if (Mode==MO_HOLTER_PM) PMDetect = 1;
//-------------------------------------------------------------------------------
					ACQ_Init(ACQ_MODE_8B_20UV_256SPS);
					State=HOLTER;
					if (Dur_Code==DC_24HR) Set_Remaining_Time (HO24HR); 
					else if (Dur_Code==DC_48HR) Set_Remaining_Time (HO48HR);
					else if (Dur_Code==DC_72HR) Set_Remaining_Time (HO72HR); 
					else Set_Remaining_Time (HO24HR);
				}
				//else if ((Mode==MO_HIGH_RES)||(Mode==MO_HIGH_RES_PM))
				else if (Mode==MO_HIGH_RES)
				{	//nSamples = Time * channels * FREC_HR * BytesPerSample_HR;
					nBlocks = Time * channels * FREC_HR * BytesPerSample_HR / block;//the events will be loaded in the file each nblocks  
					
					// ATENSION!!! SI CAMBIA nBlocks => DEBO CORREGIR MANUALMENTE RATE 
					//RATE = nBlocks*block/sector  lo pongo a mano para no aumentar la demora del comienzo de grabacion 
					char qStep[LStr]="0.5E-6",DynRange[LStr]="16.38E-3", RATE[LStr]="240", StoredType[LStr]="int16_t";
					char FS[LStr];		itoa(FS,FREC_HR);
					char BytexS[LStr];	itoa(BytexS,BytesPerSample_HR);					
					char ChaNum[LStr];	itoa(ChaNum,channels);					
					char PageSD[LStr];	itoa(PageSD,sector);					
					
					Insert_SignalInfo(StoredType, FS, qStep, BytexS, DynRange, RATE, ChaNum, PageSD, header); 
					
					//Prepare New Status for High-Resolution Recording Process
					ACQ_Init(ACQ_MODE_16B_05UV_1000SPS);
					State=HIGH_RES;
					if (Dur_Code==DC_10MI) Set_Remaining_Time (HR10MI); 
					else if (Dur_Code==DC_60MI) Set_Remaining_Time (HR60MI);
					else Set_Remaining_Time (HR10MI); 
				}
				
				/*char DE = (nSamples/block)/10; 
				char RE = (nSamples/block)%10;
				nBlocks = (DE*10)+RE; //the events will be loaded in the file each nblocks  */
				//Test_Screen1Num("nBlocks",nBlocks);
				
				cBlocks = 0;

//-------------corregido en version "GBI-3SM FW v1.2 2007-10-25 - 1Ch of 3 Sincro"				
/* 
				file_fopen(&file, &efs.myFs,"ecg3sm.dat", 'w');
				//Write Patient Header 
				file_write(&file, sizeof(header), header);
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				fs_umount( &efs.myFs );
				file_fopen(&file, &efs.myFs,"ecg3sm.dat", 'a');
*/
				file_fopen(&file, &efs.myFs,"ecg3sm.dat", 'a');
				//Write Patient Header 
				file_write(&file, sizeof(header), header);
//-------------corregido en version "GBI-3SM FW v1.2 2007-10-25 - 1Ch of 3 Sincro"				
				
				Refresh_LCD= 1;
				Beep(3000, 25);
			}
			break;
		case ABOUT:
			if (Refresh_LCD)
				{	About_Screen();
					Refresh_LCD= 0;
				}
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
				{	State= START;
					Refresh_LCD= 1;
				}
			else if (Buttons & BT_RIGHT)
				{	State= ABOUT;
					Refresh_LCD= 1;
				}
			break;
		case HOLTER:
			if (Study_Finished)
			{	// se utilizaria para actualizar la cabecera de archi con el tiempo real de registro y 
				// y el numero de datos de la señal 
			}
			else if (Record_Ended && !Study_Finished)
			{	EndSeconds = scnds;
				ACQ_Stop();
				
				signalBuff = GetRecBuff();
				if ((signalBuff != NULL) && (!Timer_Active2))
					//Timer_Active2 is equivalent to Suspend-Storage
					file_write(&file, REC_BUFF_LEN, signalBuff);
				
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				fs_umount( &efs.myFs );
				Stop_Holter_Screen();
				Study_Finished= 1;
			}
			
			else if (!Record_Ended && !Study_Finished)
			{	if (cBlocks==nBlocks) 
				{	Event_List=0; 
					
					ArrayOfEvent[KeySector] = 0xFFFF0000;
					ArrayOfEvent[KeySector+1] = 0xFFFF0000;
					
					ActSeconds = scnds; // RTC SECONDS 
					TimeinSector = ActSeconds - InitSeconds; // [SEC] BETWEEN THE ACTUAL TIME AND THE START OF STUDY
					ArrayOfEvent[RealTime] = TimeinSector; 
					
					BatteryState= ReadVoltage(4); 
					ArrayOfEvent[StarPoint_Vb] = BatteryState;
					ArrayOfEvent[StarPoint_Vccio] = ReadVoltage(5);
					ArrayOfEvent[StarPoint_Vcore] = ReadVoltage(6);
					ArrayOfEvent[StarPoint_Vref]  = ReadVoltage(7);
					
					file_write(&file, sizeof(ArrayOfEvent),ArrayOfEvent);
					
					cBlocks=0;
					PM_Event = StarPoint_PM;
					for (unsigned char i=0; i<128; i++)
						ArrayOfEvent[i] = 0;
				}
				//------------------------------------------------------------------------------------------
				
				signalBuff = GetRecBuff();
				if ((signalBuff != NULL) && (!Timer_Active2))
					//Timer_Active2 is equivalent to Suspend-Storage
				{	file_write(&file, REC_BUFF_LEN, signalBuff);
					cBlocks++;
					//The following four instructions are necessary to update the FAT dinamically
					//allowing card removal at any time. The file ECGSM is closed and then
					//reopened in "Appending Mode" 'a' to continue recording
					if (Update_FAT)
					{	file_fclose(&file);
						fs_flushFs( &(efs.myFs) );
						fs_umount( &efs.myFs );
						file_fopen(&file, &efs.myFs, "ecg3sm.dat", 'a');
						Update_FAT=0;
					}
				}
				//The function Get_Remaining_Time() is executed in background, to update
				//the variable Remaining_Time and eventually raise the Flag New_second
				if (New_Second)
				{	New_Second=0;
					Refresh_LCD=1;
					gmtime_r(&scnds, &Actual_Date_Time);
					//NOTE: The timer scnds is used for count the seconds in the recording study 
					//The proper function should be RTC_GetSeconds(&scnds), but Processor stalls 
					//when executing during acquisition that instruction or	Get_Date_Time(&Actual_Date_Time);
					if ((!Low_Bat) && (ReadVoltage(4)<900))
					//No former Low_Battery but new Low Battery Voltage
					{	Low_Bat=1;
						Actual_Config.cf_lowbat= Low_Bat;
						FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));
					}
				}
				if (!Down_Screen)
					Up_Holter_Screen();
				else  //Down_Screen
				{	if (!Timer_Active)
						Down_Screen = 0;
					Down_Holter_Screen();
				}
				Buttons = GetPressedButtons();
				if (((Buttons & BT_LEFT)==BT_LEFT) & ((Buttons & BT_RIGHT)==BT_RIGHT))
					//Reverse Screen
				{	Down_Screen= 1;
					Start_Delay(FIVESECS);
					Timer_Active= 1;
				}
				else if (((Buttons & BT_RIGHT)==BT_RIGHT) & ((Buttons & BT_OK)==BT_OK))
					//Suspend Storage Temporarily to Remove the Card
				{	Start_Delay2(FIVESECS);
					Timer_Active2= 1;// impplies Suspend_Storage= 1;
					
					//Update FAT before remove memory card  
					file_fclose(&file);
					fs_flushFs( &(efs.myFs) );
					fs_umount( &efs.myFs );
					file_fopen(&file, &efs.myFs, "ecg3sm.dat", 'a');
				}
				else if ((Buttons & BT_OK) | (Buttons & BT_LEFT) | (Buttons & BT_RIGHT))
					//PAE 
				{	ActSeconds = scnds; // RTC SECONDS 
					Capture_Event(ActSeconds);
					Beep(3000, 25);
				}
			}
			break;
		case HIGH_RES:
			if (Study_Finished)
			{	/*//Total time of the recording 
				TRecorded_Sec = EndSeconds - InitSeconds; // [sec]
				
				//Number of Samples [Bytes] =
				//					TRecorded_Sec [sec] x Number of Channels [cha] x 
				//					Sampling Rate [sample/ sec / cha] x BytesPerSample [bytes/Sample] 
				Samples_Number= TRecorded_Sec * 3 * 1000 * 2;
				
				Test_Screen("calculo datos");wait(100);
				 
				file_fopen(&file, &efs.myFs, "ecg3sm.dat", 'r'); 
				file_read( &file, sizeof(header), header);
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				fs_umount( &efs.myFs );
				
				Test_Screen("leo header");wait(100);
				
				char TimeRecorded[LStr];
				itoa(TimeRecorded,TRecorded_Sec);
				
				char SamplesNumber[LStr];
				itoa(SamplesNumber, Samples_Number);
				
				Insert_RecordingEndInfo(TimeRecorded,SamplesNumber,header);
				
				Test_Screen("cargo header");wait(100);
				
				file_fopen(&file, &efs.myFs,"ecg3sm.dat", 'w');
				//Write Patient Header 
				
				if (file_setpos(&file,0)!=0)
					{Test_Screen("Pos mayor a size");wait(100);}
				else 
					{Test_Screen("Pos valida");wait(100);}
				
				file_write(&file,sizeof(header), header);
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				fs_umount( &efs.myFs );
				
				Test_Screen("escribo header");wait(100);
				
				for(;;);*/
			}
			else if (Record_Ended && !Study_Finished)
			{	EndSeconds = scnds;
				ACQ_Stop();
				
				signalBuff = GetRecBuff();
				if ((signalBuff != NULL) && (!Timer_Active2))
					//Timer_Active2 is equivalent to Suspend-Storage
					file_write(&file, REC_BUFF_LEN, signalBuff);
				
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				fs_umount( &efs.myFs );
				Stop_High_Res_Screen();
				Study_Finished= 1;
			}
			else if (!Record_Ended && !Study_Finished)
			{	if (cBlocks==nBlocks) 
				{	//Event_List=0; no hay de esto en high res 
					
					ArrayOfEvent[KeySector] = 0xFFFF0000;
					ArrayOfEvent[KeySector+1] = 0xFFFF0000;
					
					ActSeconds = scnds; // RTC SECONDS 
					TimeinSector = ActSeconds - InitSeconds; // [SEC] BETWEEN THE ACTUAL TIME AND THE START OF STUDY
					ArrayOfEvent[RealTime] = TimeinSector; 
					
					BatteryState = ReadVoltage(4); 
					ArrayOfEvent[StarPoint_Vb] = BatteryState;
					ArrayOfEvent[StarPoint_Vccio] = ReadVoltage(5);
					ArrayOfEvent[StarPoint_Vcore] = ReadVoltage(6);
					ArrayOfEvent[StarPoint_Vref]  = ReadVoltage(7);
					
					file_write(&file, sizeof(ArrayOfEvent),ArrayOfEvent);
					
					cBlocks=0;
					PM_Event = StarPoint_PM;
					for (unsigned char i=0; i<128; i++)
						ArrayOfEvent[i] = 0;
				}
				//------------------------------------------------------------------------------------------
				
				signalBuff = GetRecBuff();
				if (signalBuff != NULL)
				{	file_write(&file, REC_BUFF_LEN, signalBuff);
					cBlocks++;
					//The following four instructions are necessary to update the FAT dinamically
					//allowing card removal at any time. The file ECGSM is closed and then
					//reopened in "Appending Mode" 'a' to continue recording
					if (Update_FAT)
					{	file_fclose(&file);
						fs_flushFs( &(efs.myFs) );
						fs_umount( &efs.myFs );
						file_fopen(&file, &efs.myFs, "ecg3sm.dat", 'a');
						Update_FAT=0;
					}
				}
				//The function Get_Remaining_Time() is executed in background, to update
				//the variable Remaining_Time and eventually raise the Flag New_second
				if (New_Second)
				{	New_Second=0;
					Refresh_LCD=1;
					gmtime_r(&scnds, &Actual_Date_Time);
					//NOTE: The timer scnds is used for count the seconds in the recording study 
					//The proper function should be RTC_GetSeconds(&scnds), but Processor stalls 
					//when executing during acquisition that instruction or	Get_Date_Time(&Actual_Date_Time);
					if ((!Low_Bat) && (ReadVoltage(4)<900))
					//No former Low_Battery but new Low Battery Voltage
					{	Low_Bat=1;
						Actual_Config.cf_lowbat= Low_Bat;
						FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));
					}
				}
				if (Refresh_LCD)
				{	High_Res_Screen();
					Refresh_LCD= 0;
				}
				Buttons = GetPressedButtons();
				if (Buttons & BT_OK)
				{	Record_Ended= 1;
					Refresh_LCD= 1;
					Beep(3000, 25);
				}
			}
			break;
		default:
			Error_Type= ES1;
			Error_Screen();
	}

return(0);

}


