#include <inttypes.h>
#include <string.h>
#include "efs.h"
#include <gbuff.h>
#include <Buttons.h>
#include <appdecl.h>
#include <screendecl.h>
#include <time.h>

#define RAMFUNC __attribute__ ((long_call, section (".fastrun")))

static short UpDate_LCD = 0;

EmbeddedFileSystem efs;
EmbeddedFile file;

char header[2048] = {
#include "Header256_20u.c"
};
char headerhr[2048] = {
#include "Header1000_0.5u.c"
};
char headerpat[1024] = {
#include "Header_gbi.pat.c"
};
//Buffer to read the GBI.PAT patient file
#define PAT_BUFFER_LENGTH 1024
char rbuffer[PAT_BUFFER_LENGTH];
//Strings corresponding to Patient ID, Surname and Name
int cont = 0;

#define ID_LENGTH 9
#define NAME_LENGTH 32
char id_str[ID_LENGTH], temp_id_str[ID_LENGTH]={};
char su_str[NAME_LENGTH], na_str[NAME_LENGTH];
unsigned char *p_id;
//Variable Declaration for Application Module
int State, Error_Type, Buttons, New_Trace;
int Lang, Mode,Dur_Code, PM_Det, LCD_Contrast, Low_Bat;//
uint32_t Wait_End, Wait_End2;
uint32_t Remaining_Time, Next_tick_Check, RT_Seconds=0, RT_Seconds_Old=0;
uint32_t scnds=0, NL_Timer=0; //Variables for testing the RTC
//Language: 0 => English; 1 => Spanish; 2 => Portuguese
unsigned char Refresh_LCD=0, Timer_Active=0, Timer_Active2=0;
unsigned char Down_Screen=0, New_Second=0, New_Event=0;
unsigned char Record_Ended=1, Study_Finished=0, Update_FAT=0;
unsigned char PatID_Change, ID_Param;
unsigned char Date_Time_Change=0, Date_Time_Set=0, DT_Param=0;
unsigned char Settings_Change=0, Settings_Set=0, SET_Param=0;
unsigned char Event_List=0;
uint8_t * signalBuff;

//External Variable Declaration
extern uint32_t tick;
extern int16_t graphSample[];
//External Constant Declaration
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
}
//---------------------------------------------------------------------------------------
//  Function Name       : Check_Config Array
//  Object              : to check the Consistency of a Config Array
//  Input Parameters    : Config Array Address
//  Output Parameters   : none. The Config Array member values may become modified
//---------------------------------------------------------------------------------------
void Check_Config (cfg * pCF)
{
	if (((*pCF).cf_mode!=MO_HOLTER) && ((*pCF).cf_mode!=MO_HIGH_RES))
			(*pCF).cf_mode=MO_HOLTER; //Holter mode
	if (((*pCF).cf_mode==MO_HOLTER) && 
		(((*pCF).cf_dcode!=DC_24HR) && ((*pCF).cf_dcode!=DC_48HR) && ((*pCF).cf_dcode!=DC_72HR)))
			(*pCF).cf_dcode=DC_24HR; //Holter 24 hours
	else if (((*pCF).cf_mode==MO_HIGH_RES) && 
		(((*pCF).cf_dcode!=DC_10MI) && ((*pCF).cf_dcode!=DC_60MI)))
			(*pCF).cf_dcode=DC_10MI; //High-Res 10 min

	if (((*pCF).cf_lang)<0 || ((*pCF).cf_lang>NLANGUAGE-1))
			(*pCF).cf_lang=0;//English
	if (((*pCF).cf_pm!=0) && ((*pCF).cf_pm!=1))
			(*pCF).cf_pm=0;//PM Detection Disabled	
	if (((*pCF).cf_lcdc<0) || ((*pCF).cf_lcdc>20))
			(*pCF).cf_lcdc=10;//mid_point contrast. Not currently used

	// x andrea
	if (((*pCF).cf_lowbat!=0) && ((*pCF).cf_lowbat!=1))
			(*pCF).cf_lowbat=0;//Battery OK
	
	if (((*pCF).cf_SerialNum<157030100) || ((*pCF).cf_SerialNum>159129999))
			(*pCF).cf_SerialNum=0;

/*Duration Time and Duration unit not checked
	if (((*pCF).cf_dtime<0) || ((*pCF).cf_dtime>??))
			(*pCF).cf_dtime=24;
	if (((*pCF).cf_dunit)<0 || ((*pCF).cf_dunit>??))
			(*pCF).cf_dunit=0;*/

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
	if (((*pDT).tm_year<107) || ((*pDT).tm_year>140))
			(*pDT).tm_year=107;
	if (((*pDT).tm_hour)<0 || ((*pDT).tm_hour>23))
			(*pDT).tm_hour=8;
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
void Capture_Event(void)
{
	Event_List=1;
	Copy_RTime_Arrays(&Event_Date_Time, &Actual_Date_Time);
	/*Update of Event List should be placed Here*/
}

//===== PATIENT STRING EXTRACTION FUNCTIONS =============================================
//*--------------------------------------------------------------------------------------
//* Function Name       : Patient Id String Extraction
//* Object              : to get the Patien ID String
//* Input Parameters    : pointer to string, pointer to patient demographic buffer
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Get_PatId (char * str, char * buffer)
{
//Note: the ID number appears in the position 55 and ends with CR and LF
	unsigned char I;
	for (I=0; (I<ID_LENGTH); I++)
	{
	*str++= *buffer++;
	}
	*str= 0;
}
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
	{
	*pD++= *pS++;
	}
	*pD= 0;
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Patient Id String Extraction
//* Object              : to get the Patien ID String
//* Input Parameters    : pointer to string, pointer to patient demographic buffer
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Get_PatInfo (char * pid, char * psu, char *pna, char * buffer)
{
	unsigned char i;
	//Note: the Patient ID number appears in the position 55, 56 OR 57, depending on the
	//Date Length, and ends with CR and LF.
	//Advance pointer 47 positions to be in the "Processed Hours" field
	//for (i=0; i<48; i++) {buffer++;}
	//Find end of "Processed Hours" field
	//while (*buffer!=0x0D) {buffer++;}
	
	//Find end of "fecha: " field, 1st field  
	while (*buffer!=0x0D) {buffer++;} //advance pointer to CR position
	//Advance up to next field
	buffer++;//jump CR
	buffer++;//jump LF

	//Find end of "hora: " field, 2nd field 
	while (*buffer!=0x0D) {buffer++;} //advance pointer to CR position
	//Advance up to next field
	buffer++;//jump CR
	buffer++;//jump LF
	
	//Find end of "hs. procesadas: " field, 3th field
	while (*buffer!=0x0D) {buffer++;} //advance pointer to CR position
	//Advance up to next field
	buffer++;//jump CR
	buffer++;//jump LF	
	
	//ID Title ("DNI: " => 5 characters), 4th field
	//The Space after ":" is considered
	for (i=0; i<5; i++) {buffer++;}
	//Get Patient ID
	for (i=0; *buffer!=0x0D; i++)
	{ *pid++= *buffer++; }
	*pid= 0;
	//Advance up to next field
	buffer++;//jump CR
	buffer++;//jump LF
	
	//5th field, Patient Surname appears 10 characters after the CR and LF ending the PATID field
	//"apellido: " => 10 characters, THEN advance pointer 10 positions
	for (i=0; i<10; i++) {buffer++;}
	//Get Patiente Surname
	for (i=0; *buffer!=0x0D; i++)
	{ *psu++= *buffer++; }
	*psu= 0;
	//Advance up to next field
	buffer++;//jump CR
	buffer++;//jump LF
	
	//6th field, Patient Name appears 8 characters after the CR and LF ending the PATID field
	//"nombre:" => 8 characters, THEN advance pointer 8 positions
	for (i=0; i<8; i++) {buffer++;}
	//Get Patiente Name
	for (i=0; (i<NAME_LENGTH)&&(*buffer!=0x0D); i++)
	{ *pna++= *buffer++; }
	*pna= 0;
}

/*FORMER VERSION - DELETE AFTER TESTING
void Get_PatInfo (char * pid, char * psu, char *pna, char * buffer)
{
	unsigned char i, aux;
	//Note: the Patient ID number appears in the position 57 and ends with CR and LF.
	//Advance pointer 57 positions
	for (i=0; i<57; i++) {buffer++;}
	//Get Patient ID
	for (i=0; (i<ID_LENGTH)&&(*buffer!=0x0D); i++)
	{ *pid++= *buffer++; }
	*pid= 0;
	//Advance up to next field
	while ( ((aux=*buffer++)==0x0D) || aux==0x0A );//Do Nothing - Wait
	//Note: the Patient Surname appears 10 characters after the CR and LF ending the PATID field
	//Advance pointer 10 positions
	for (i=0; i<9; i++) {buffer++;}
	//Get Patiente Surname
	for (i=0; (i<NAME_LENGTH)&&(*buffer!=0x0D); i++)
	{ *psu++= *buffer++; }
	*psu= 0;
	//Advance up to next field
	//if (*buffer++!=0x0D) {};
	while ( ((aux=*buffer++)==0x0D) || aux==0x0A ); //Do Nothing - Wait
	//Note: the Patient Surname appears 8 characters after the CR and LF ending the PATID field
	//Advance pointer 8 positions
	for (i=0; i<7; i++) {buffer++;}
	//Get Patiente Name
	for (i=0; (i<NAME_LENGTH)&&(*buffer!=0x0D); i++)
	{ *pna++= *buffer++; }
	*pna= 0;
}
*/
//*--------------------------------------------------------------------------------------
//* Function Name       : Patient Id String insertion
//* Object              : to insert the Patient ID String in the header
//						  si incerto un numero de ID voy a suponer que todos los demas datos del buffer 
//						  no son correctos y por lo tanto los voy a borrar, para evitar cometer errores.
//						  El WinTer por defecto no permite la carga del estudio si los demas datos no 
//						  se completan correctamente. Esto evita errores de carga que puede pasar inadvertida 
//* Input Parameters    : pointer to ID string (Array Name),
//						  pointer to patient demographic buffer (Array Name)
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Insert_PatID (char * pid, char * buffer)
{
	int i=0, j,k=0;
	char b[PAT_BUFFER_LENGTH], *ps; //create recipient buffer and string pointer
	char  nac[11] = "__/__/____";//0x5F, 0x5F, 0x2F, 0x5F, 0x5F, 0x2F, 0x5F, 0x5F, 0x5F, 0x5F, 0x0D, 0x0A 
	char date[11] = "01/01/1800";//0x5F, 0x5F, 0x2F, 0x5F, 0x5F, 0x2F, 0x5F, 0x5F, 0x5F, 0x5F, 0x0D, 0x0A 

	//make string pointer to point to input buffer
	ps= buffer;

	//delete the informtion in the 1st field, "fecha: ", and load the field with the default date required by WinTer
	// "fecha: " => 7 characters, folowed by 01/01/2007 
	for (i=0; i<7; i++) {b[i]= *ps++;} // copy the title
	j=i;k=0;
	for (; i<j+10; i++) {b[i]=date[k]; k++; *ps++;} // copy the date, 10 characters
	b[i]=*ps++; i++;//Copy CR 
	b[i]=*ps++; i++;//Copy LF  

	//Copy the title "hora: " => 6 characters
	j=i;
	for (; i<j+6; i++) {b[i]= *ps++;}
	while (*ps!=0x0D){ps++;};//Skip data
	b[i]=*ps++; i++;//Copy CR 
	b[i]=*ps++; i++;//Copy LF  
	
	//Copy the title "hs. procesadas: " => 16 characters
	j=i;
	for (; i<j+16; i++) {b[i]= *ps++;}
	while (*ps!=0x0D){ps++;}; //Skip data
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//Copy the title "DNI: " => 5 characters
	j=i;
	for (; i<j+5; i++) {b[i]= *ps++;}
	//insert new patient id
	while (*ps!=0x0D){ps++;}; //Skip data
	for (j=0; (j<ID_LENGTH)&&(*pid!=0); j++)
		{b[i]= *pid++; i++;}
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//Copy the title "apellido: " => 10 characters
	j=i;
	for (; i<j+10; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;}; //Skip data
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//Copy the title "nombre: " => 8 characters
	j=i;
	for (; i<j+8; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;}; //Skip data
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//Copy the title "domicilio:  " => 12 characters
	j=i;
	for (; i<j+12; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;}; //Skip data
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//Copy the title "telefono:  " => 11 characters
	j=i;
	for (; i<j+11; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;}; //Skip data
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//delete the informtion field "fecha de nacimiento: ", and load the field with the default data required by WinTer
	// "fecha de nacimiento: " => 21 characters, folowed by __/__/____ 
	j=i;
	for (; i<j+21; i++) {b[i]= *ps++;} //copy the title
	j=i;k=0;
	for (; i<j+10; i++) {b[i]=nac[k]; k++; *ps++;} //copy default data 
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//Copy the title "edad: " => 6 characters
	j=i;
	for (; i<j+6; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;};//Skip data
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//Copy the title "sexo: " => 6 characters
	j=i;
	for (; i<j+6; i++) {b[i]= *ps++;} 	//copy the title
	b[i]= 0x4D; ps++; i++; //copy default data "M"
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//Copy the title "peso:  " => 7 characters
	j=i;
	for (; i<j+7; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;}; //Skip data
	b[i]=*ps++; i++; //Copy CR 
	b[i]=*ps++; i++; //Copy LF  
	
	//Copy the title "altura:  " => 9 characters
	j=i;
	for (; i<j+9; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;};//Skip data
	b[i]=*ps++; i++;//Copy CR 
	b[i]=*ps++; i++;//Copy LF  
	
	//Copy the title "referido por:  " => 15 characters
	j=i;
	for (; i<j+15; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;};//Skip data
	b[i]=*ps++; i++;//Copy CR 
	b[i]=*ps++; i++;//Copy LF  
	
	//Copy the title "medico: " => 8 characters
	j=i;
	for (; i<j+8; i++) {b[i]= *ps++;} //copy the title
	b[i]= 0x32,*ps++; i++; //copy default data "2" 
	b[i]= 0x30,*ps++; i++; //copy default data "0"
	while (*ps!=0x0D){ps++;};//Skip data
	b[i]=*ps++; i++;//Copy CR 
	b[i]=*ps++; i++;//Copy LF  
	
	//Copy the title "indicacion:  " => 13 characters
	j=i;
	for (; i<j+13; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;};//Skip data
	b[i]=*ps++; i++;//Copy CR 
	b[i]=*ps++; i++;//Copy LF  
	
	//Copy the title "medicacion:  " => 13 characters
	j=i;
	for (; i<j+13; i++) {b[i]= *ps++;} //copy the title
	while (*ps!=0x0D){ps++;};//Skip data
	b[i]=*ps++; i++;//Copy CR 
	b[i]=*ps++; i++;//Copy LF  
	
	//load the rest of the recipient buffer 
	for (; i<PAT_BUFFER_LENGTH; i++)
		{b[i] = *ps++;}

	//recipient buffer was filled in. Update the input buffer with its contents
	for (i=0; i<PAT_BUFFER_LENGTH;i++)
		{*buffer++= b[i];}
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Clear Patient Name
//* Object              : to remove the Patient Surname and Name in the Patient Data Buffer
//* Input Parameters    : pointer to patient demographic buffer
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Clear_Patient_Name (char * buffer)
{
	int i,j;
	//create recipient buffer and string pointer
	char b[PAT_BUFFER_LENGTH], *ps; 
	//make string pointer to point to input buffer
	ps= buffer;
	//copy first 57 characters into recipient buffer
	for (i=0; i<57; i++)
		{b[i]= *ps++;}
	
	//copy Patient ID into recipient buffer
	while (*ps!=0x0D) {b[i]=*ps++; i++;}
	//Copy CR and LF that follows the Patient ID
	b[i]=*ps++; i++;//CR
	b[i]=*ps++; i++;//LF
	
	//Note: the Patient Surname appears 10 characters after the CR and LF ending the PATID field
	//Copy the Surname Title
	j=i;
	for (; i<j+9; i++) {b[i]= *ps++;}
	//Skip Surname Data
	while (*ps!=0x0D) {ps++;};
	//Copy CR and LF that follows the Patient Surname
	b[i]=*ps++; i++;//CR
	b[i]=*ps++; i++;//LF
	
	//Note: the Patient Name 8 characters after the CR and LF ending the Surname Field
	//Copy the Name Title
	j=i;
	for (; i<j+7; i++) {b[i]= *ps++;}
	//Skip Name Data
	while (*ps!=0x0D){ps++;};
	//Copy CR and LF that follows the Patient Name
	b[i]=*ps++; i++;
	b[i]=*ps++; i++;
	
	//complete the Recipient buffer with the remaining information
	for (;i<PAT_BUFFER_LENGTH;i++)
		{b[i]=*ps++;}
	
	//recipient buffer was filled in. Update the input buffer with its contents
	for (i=0; i<PAT_BUFFER_LENGTH;i++)
	{*buffer++= b[i];}
}

//---------------------------------------------------------------------------------------
//  Function Name       : Patient_ID_Modification
//  Object              : to set the Actual Patient ID
//  Input Parameters    : none.
//  Output Parameters   : none. The real Patient ID may become modified
//---------------------------------------------------------------------------------------
void PatID_Modif (void)
{
	int i;
	char * bufferPat, * header_Pat;
	bufferPat = rbuffer; 
	header_Pat = headerpat;

	if (Refresh_LCD)
		{
		PatID_Param_Screen();
		Refresh_LCD= 0;
		}
	Buttons = GetPressedButtons();
	if (Buttons & BT_LEFT)
		{
		if (ID_Param!=0) ID_Param= (ID_Param - 1) % 13;
		else ID_Param=12;
		Refresh_LCD= 1;
		}
	else if (Buttons & BT_RIGHT)
		{
		ID_Param= (ID_Param + 1) % 13;
		Refresh_LCD= 1;
		}
	else if (Buttons & BT_OK)
		{
		if (ID_Param== 11) //Enter Option
			{
			Copy_Strings(id_str, temp_id_str, ID_LENGTH);
			
			// asigno HeaderPat x defecto a rbuffer para corregir luego el valor del ID 
			for (i=0; i<PAT_BUFFER_LENGTH; i++) 
				*bufferPat++ = *header_Pat++;
			Insert_PatID(id_str, rbuffer); 

			//Update Pat.gbi file!
			if (file_fopen(&file, &efs.myFs, "gbi.pat", 'w') != 0)
				rmfile(&efs.myFs,"gbi.pat");
			file_fopen(&file, &efs.myFs, "gbi.pat", 'w');
			//Write Patient Header = rbuffer on the Record File
			file_write(&file, sizeof(rbuffer), rbuffer);
			file_fclose(&file);
			fs_flushFs( &(efs.myFs) );
			fs_umount( &efs.myFs );
			}
		if ((ID_Param==10) || (ID_Param==11)) //Cancel or Enter Options
			{
				ID_Param=10;
				State= PATID;
				PatID_Change=0;
				Refresh_LCD=1;
			}
		else //((ID_Param!=10) && (ID_Param!=11)) => ID_Param points
			 //to "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" or "Back"
			{
				if (cont<ID_LENGTH) // load just 12 digits of ID patient
				{
					switch (ID_Param)
					{
						case 0:
							*p_id++= '0';	*p_id=0;cont++;
							break;
						case 1:
							*p_id++= '1';	*p_id=0;cont++;
							break;
						case 2:
							*p_id++= '2';	*p_id=0;cont++;
							break;
						case 3:
							*p_id++= '3';	*p_id=0;cont++;
							break;
						case 4:
							*p_id++= '4';	*p_id=0;cont++;
							break;
						case 5:
							*p_id++= '5';	*p_id=0;cont++;
							break;
						case 6:
							*p_id++= '6';	*p_id=0;cont++;
							break;
						case 7:
							*p_id++= '7';	*p_id=0;cont++;
							break;
						case 8:
							*p_id++= '8';	*p_id=0;cont++;
							break;
						case 9:
							*p_id++= '9';	*p_id=0;cont++;
							break;
						//case 12:
						//	*(--p_id)= 0;cont--;
						//	break;
					
					}
				}
				if (ID_Param== 12) //Back Option
				{ 
					*(--p_id)= 0;
					cont--;
				}
				State= PATID;
				PatID_Change=1;
				Refresh_LCD=1;
			}
		}
}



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
	{
		if (Refresh_LCD)
			{
			Date_Time_Param_Screen();
			Refresh_LCD= 0;
			}
		Buttons = GetPressedButtons();
		if (Buttons & BT_LEFT)
			{
			if (DT_Param!=0) DT_Param= (DT_Param - 1) % 8;
			else DT_Param=7;
			Refresh_LCD= 1;
			}
		else if (Buttons & BT_RIGHT)
			{
			DT_Param= (DT_Param + 1) % 8;
			Refresh_LCD= 1;
			}
		else if (Buttons & BT_OK)
			{
			if (DT_Param== 7)
				{
					Copy_RTime_Arrays(&Actual_Date_Time, &Temp_Date_Time);
					Set_Date_Time(&Actual_Date_Time);
				};
			if ((DT_Param==6) || (DT_Param==7))
				{
					DT_Param=0;
					State= DATE_TIME;
					Date_Time_Change=0;
					Date_Time_Set=0;
					Refresh_LCD=1;
				}
			else //((DT_Param!=6) && (DT_Param!=7)) => DT_Param points
				 //to Month (0) , Day (1) , Year (2), Hour (3), Minute (4) or Second (5)
				{
					State= DATE_TIME;
					Date_Time_Change=1;
					Date_Time_Set=1;
					Refresh_LCD=1;
				}
			}
	}
else //Date_Time_Set
	{
		if (Refresh_LCD)
			{
			Date_Time_Data_Screen();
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
			{
				switch (DT_Param)
				{
					case 0:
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
			{
				switch (DT_Param)
				{
					case 0:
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
			{
			State= DATE_TIME;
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
	{
		if (Refresh_LCD)
			{
			Settings_Param_Screen();
			Refresh_LCD= 0;
			}
		Buttons = GetPressedButtons();
		if (Buttons & BT_LEFT)
			{
			if (SET_Param!=0) SET_Param= (SET_Param - 1) % 5;
			else SET_Param=4;
			Refresh_LCD= 1;
			}
		else if (Buttons & BT_RIGHT)
			{
			SET_Param= (SET_Param + 1) % 5;
			Refresh_LCD= 1;
			}
		else if (Buttons & BT_OK)
			{
			if (SET_Param== 4)
				{
					Copy_Config_Arrays(&Actual_Config, &Temp_Config);
					FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));					
				}
			if ((SET_Param==3) || (SET_Param==4))
				{
					//CANCEL or ENTER rewrites the dynamic configuration variables with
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
				{
					State= SETTINGS;
					Settings_Change=1;
					Settings_Set=1;
					Refresh_LCD=1;
				}
			}
	}
else //Settings_Set
	{
		if (Refresh_LCD)
			{
			Settings_Data_Screen();
			Refresh_LCD= 0;
			}
		Buttons = GetPressedButtons();
		// cf_mode;//Mode =>	0: Holter (MO_HOLTER) ; 1: High_Res (MO_HIGH_RES)
		// cf_dcode;//Duration Code => 	0: 24hr (DC_24HR); 1: 48hr (DC_48HR); 2: 72hr (DC_72HR);
		//								3: 10min (DC_10MI); 4: 1hr (DC_60MI); .. 10:free;
		// cf_dtime;//Duration Time => value
		// cf_dunit;//Duration Unit => 0: Hours; 1: Minues
		// cf_lang;//Language => 0: ENGLISH; 1: SPANISH; 2: PORTUGUESE
		// cf_pm;//PaceMaker Detection => 0: Disabled; 1: Enabled
		//int cf_lcdc;//LCD Contrast Level => 0: 0 percent; 20: 100 percent
		if (Buttons & BT_LEFT)
			{
				switch (SET_Param)
				{
					case 0:
						if (Temp_Config.cf_mode==MO_HIGH_RES)
							{
							Temp_Config.cf_mode=MO_HOLTER;
							Temp_Config.cf_dcode=DC_24HR;
							}
						else 
							{
							Temp_Config.cf_mode=MO_HIGH_RES;
							Temp_Config.cf_dcode=DC_10MI;
							}
						break;
					case 1:
						//Check High_Res case
						if ((Temp_Config.cf_mode==MO_HIGH_RES)&&(Temp_Config.cf_dcode==DC_10MI))
							Temp_Config.cf_dcode=DC_60MI;
						else if ((Temp_Config.cf_mode==MO_HIGH_RES)&&(Temp_Config.cf_dcode==DC_60MI))
							Temp_Config.cf_dcode=DC_10MI;
						//Check Holter case
						if ((Temp_Config.cf_mode==MO_HOLTER)&&(Temp_Config.cf_dcode==DC_24HR))
							Temp_Config.cf_dcode=DC_72HR;
						else if ((Temp_Config.cf_mode==MO_HOLTER)&&(Temp_Config.cf_dcode==DC_48HR))
							Temp_Config.cf_dcode=DC_24HR;
						else if ((Temp_Config.cf_mode==MO_HOLTER)&&(Temp_Config.cf_dcode==DC_72HR))
							Temp_Config.cf_dcode=DC_48HR;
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
			{
				switch (SET_Param)
				{
					case 0:
						if (Temp_Config.cf_mode==MO_HIGH_RES)
							{
							Temp_Config.cf_mode=MO_HOLTER;
							Temp_Config.cf_dcode=DC_24HR;
							}
						else 
							{
							Temp_Config.cf_mode=MO_HIGH_RES;
							Temp_Config.cf_dcode=DC_10MI;
							}
						break;
					case 1:
						//Check High_Res case
						if ((Temp_Config.cf_mode==MO_HIGH_RES)&&(Temp_Config.cf_dcode==DC_10MI))
							Temp_Config.cf_dcode=DC_60MI;
						else if ((Temp_Config.cf_mode==MO_HIGH_RES)&&(Temp_Config.cf_dcode==DC_60MI))
							Temp_Config.cf_dcode=DC_10MI;
						//Check Holter case
						if ((Temp_Config.cf_mode==MO_HOLTER)&&(Temp_Config.cf_dcode==DC_24HR))
							Temp_Config.cf_dcode=DC_48HR;
						else if ((Temp_Config.cf_mode==MO_HOLTER)&&(Temp_Config.cf_dcode==DC_48HR))
							Temp_Config.cf_dcode=DC_72HR;
						else if ((Temp_Config.cf_mode==MO_HOLTER)&&(Temp_Config.cf_dcode==DC_72HR))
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
			{
			State= SETTINGS;
			Settings_Change=1;
			Settings_Set=0;
			Refresh_LCD=1;
			}
	}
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
	Timer_Active= 0;
	Timer_Active2= 0;
	Record_Ended=1; //Avoids modification of Remaining Time in Background
	Study_Finished=0;
	
	//Retrieval of stored Configuration Information -----------------------
	//Get Actual Config from Flash
	Actual_Config = *pFlash_var;
	
	/* load the seria lnumber of device */
	int SerialN=157060147;
	Actual_Config.cf_SerialNum=SerialN;
	FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));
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
	
	//Set Configuration. Only for testing purposes
	//Definition of Default Mode. It has to be HOLTER
	//Mode= MO_HOLTER;
	//Definition of Language [get information fron non-volatile memory]
	//Lang= ENGLISH;
	//----------------------------------------------------------------------
	
	//Fixed Initial Presentation
	Init_Screen();

	//Checking of Previous Low Battery Condition
	if (Low_Bat)
	{
		if (ReadVoltage(4)>1100) //Former Low_Bat but new battery OK
		{
		Low_Bat=0;
		Actual_Config.cf_lowbat= Low_Bat;
		FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));
		Low_Bat_Screen1();
		}
		else
		{
		Low_Bat_Screen2();
		for(;;);
		}
	}
	if (ReadVoltage(4)<=1100) //Former Low_Bat but new battery OK
	{
		Low_Bat_Screen3();
		for(;;);
	}
	
	/* andrea
	
	// solo si bateria=Ok ocurre SD_PowOn
	//SD Power on
	AT91F_PIO_CfgOutput(AT91C_BASE_PIOA, SD_POW);
	AT91F_PIO_ClearOutput(AT91C_BASE_PIOA, SD_POW);
	
	fin andrea */

	/*Code temporary removed due to problems with the RTC_GetSeconds
	//Get Actual_Date_Time from RT Clock
	Get_Date_Time(&Actual_Date_Time);
	//Check Actual_Date_Time consistency
	Check_Date_Time(&Actual_Date_Time);
	//Rewrite the RT Clock the corrected information if necessary
	Set_Date_Time(&Actual_Date_Time); 
	*/
	
	//Checking of File System
	FS_Check_Screen();
	if (efs_init(&efs, 0) != 0) {FS_Error1_Screen(); for(;;);} //if error => block
	else FS_OK_Screen();

	//Checking and loading of Patient Information
	//checking of GBI.PAT file presence (Demographic Information)
	//If exists => Show Patient Surname, Name & ID
	//if does not exist => create it, fill it with standard info and go on
	if (file_fopen(&file, &efs.myFs, "gbi.pat", 'r') != 0)
	//file could not be opened => it does not exist
		{
		file_fopen(&file, &efs.myFs, "gbi.pat", 'w');
 		//Write Patient Header on the Record File
		file_write(&file, sizeof(headerpat), headerpat);
		file_fclose(&file);
		fs_flushFs( &(efs.myFs) );
		fs_umount( &efs.myFs );
		}
	file_fopen(&file, &efs.myFs, "gbi.pat", 'r');
	file_read( &file, sizeof(rbuffer), rbuffer );
	file_fclose(&file);
	fs_flushFs( &(efs.myFs) );
	fs_umount( &efs.myFs );

	//Start ECG Acquisition to show ECG on CH1, CH2 and CH3 screens
	ACQ_Init(ACQ_MODE_8B_20UV_256SPS);

	//First Screen Sheet must be Patient_Identification
	State = PATID;
	PatID_Change=0;
	Refresh_LCD = 1;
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
	{
		case PATID:
			if (!PatID_Change)
				{
				if (Refresh_LCD)
					{
						Get_PatInfo (id_str, su_str, na_str, rbuffer);
						PatID_Screen();
						Refresh_LCD= 0;
					}
				Buttons = GetPressedButtons();
				if (Buttons & BT_RIGHT)
					{
						State= CH1;
						Refresh_LCD= 1;
					}
				else if (Buttons & BT_LEFT)
					{
						State= PATID;
						PatID_Change= 0;
						Refresh_LCD= 1;
					}
				else if (Buttons & BT_OK)
					{
					cont=0;
					Copy_Strings (temp_id_str, id_str, ID_LENGTH);//Shows the former ID
//					temp_id_str[0]=0;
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
				{
					CH1_Screen();
					Refresh_LCD= 0;
					New_Trace= 1;
				}
			Refresh_LCD= Draw_ECG(graphSample[0],New_Trace);
			New_Trace=0;
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
				{
					State= PATID;
					Refresh_LCD= 1;
				}
			else if (Buttons & BT_RIGHT)
				{
					State= CH2;
					Refresh_LCD= 1;
				}
			break;
		case CH2:
			if (Refresh_LCD)
				{
					CH2_Screen();
					Refresh_LCD= 0;
					New_Trace= 1;
				}
			Refresh_LCD= Draw_ECG(graphSample[1],New_Trace);
			New_Trace=0;
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
				{
					State= CH1;
					Refresh_LCD= 1;
				}
			else if (Buttons & BT_RIGHT)
				{
					State= CH3;
					Refresh_LCD= 1;
				}	
			break;
		case CH3:
			if (Refresh_LCD)
				{
					CH3_Screen();
					Refresh_LCD= 0;
					New_Trace= 1;
				}
			Refresh_LCD= Draw_ECG(graphSample[2],New_Trace);
			New_Trace=0;
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
				{
					State= CH2;
					Refresh_LCD= 1;
				}
			else if (Buttons & BT_RIGHT)
				{
					State= SETTINGS;
					Settings_Change=0;
					Refresh_LCD= 1;
				}	
			break;
		case SETTINGS:
			if (!Settings_Change)
				{
				if (Refresh_LCD)
					{
					Settings_Screen();
					Refresh_LCD= 0;
					}
				Buttons = GetPressedButtons();
				if (Buttons & BT_LEFT)
					{
					State= CH3;
					Refresh_LCD= 1;
					}
				else if (Buttons & BT_RIGHT)
					{
					State= DATE_TIME;
					Date_Time_Change=0; //to provide robustness. Date_Time Screen shows Actual Time
					Refresh_LCD= 1;
					}
				else if (Buttons & BT_OK)
					{
					Copy_Config_Arrays(&Temp_Config, &Actual_Config);
					SET_Param=4;//Upon entering the Date_Time screen shows the ENTER option
					State= SETTINGS;
					Settings_Change=1;
					Settings_Set=0;
					Refresh_LCD= 1;
					}
				}
			else //change Settings
				Settings_Modif();
			break;
		case DATE_TIME:
			if (!Date_Time_Change)
				{
				//------ change 26/04/2007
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
				{
					UpDate_LCD = 0;
					Refresh_LCD=1;
				}
				// end of change 26/04/2007
				
				if (Refresh_LCD)
					{
					Get_Date_Time(&Actual_Date_Time); /// revisar porqu e
					Date_Time_Screen();
					Refresh_LCD= 0;
					}
				Buttons = GetPressedButtons();
				if (Buttons & BT_LEFT)
					{
					State= SETTINGS;
					Settings_Change=0;
					Refresh_LCD=1;
					}
				else if (Buttons & BT_RIGHT)
					{
					State= START;
					Refresh_LCD= 1;
					}
				else if (Buttons & BT_OK)
					{
					Copy_RTime_Arrays(&Temp_Date_Time, &Actual_Date_Time);
					DT_Param=7;//Upon entering the Date_Time screen shows the ENTER option
					State= DATE_TIME;
					Date_Time_Change=1;
					Date_Time_Set=0;
					Refresh_LCD= 1;
					}
				}
			else //Date_Time_Change
				Date_Time_Modif();			
			//GBUFF_ClrScr();
			//GBUFF_Set_xy(1,1);
			//GBUFF_LineTo(126,60);
			break;
		case START: 
			if (Refresh_LCD)
				{
					Start_Screen();
					Refresh_LCD= 0;
				}
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
				{
					State= DATE_TIME;
					Date_Time_Change=0; //to provide robustness. Date_Time Screen in presentation
					Refresh_LCD= 1;
				}
			else if (Buttons & BT_RIGHT)
				{
					State= ABOUT;
					Refresh_LCD= 1;
				}
			else if (Buttons & BT_OK)
				{
					if (Mode==MO_HOLTER)
						{ 
							Start2_Screen();
							//checking of ECGSM.DAT file presence
							//if exists => remove it. If still exists => error message
							//if does not exist => go on
							if (file_fopen(&file, &efs.myFs, "ecgsm.dat", 'w') != 0)
							{
								rmfile(&efs.myFs,"ecgsm.dat");
								if (file_fopen(&file, &efs.myFs, "ecgsm.dat", 'w') != 0)
								{FS_Error2_Screen(); for(;;);}
							}
							//Write Header on the Record File
							file_write(&file, sizeof(header), header);
							
							//Stop current acquisition if any. Start right acquisition scheme
							ACQ_Stop();
							ACQ_Init(ACQ_MODE_8B_20UV_256SPS);
							
							//Real_Time_Clock Testing
							//Init_Date_Time(&Actual_Date_Time);
							Get_Date_Time (&Actual_Date_Time);
							NL_Timer= mktime(&Actual_Date_Time);//FOR TESTING
							
							//Prepare New Status for Holter Recording Process
							Event_List=0;
							State=HOLTER;
							if (Dur_Code==DC_24HR) Set_Remaining_Time (HO24HR);
							else if (Dur_Code==DC_48HR) Set_Remaining_Time (HO48HR);
							else if (Dur_Code==DC_72HR) Set_Remaining_Time (HO72HR);
							else Set_Remaining_Time (HO24HR);
							Refresh_LCD= 1;
							Beep(3000, 25);
						}
					else if (Mode==MO_HIGH_RES)
						{
							Start2_Screen();
							//checking of ECGSMHR.DAT file presence
							//if exists => remove it. If still exists => error message
							//if does not exist => goon
							if (file_fopen(&file, &efs.myFs, "ecgsmhr.dat", 'w') != 0)
							{
								rmfile(&efs.myFs,"ecgsmhr.dat");
								if (file_fopen(&file, &efs.myFs, "ecgsmhr.dat", 'w') != 0)
								{FS_Error2_Screen(); for(;;);}
							}
							//Write Header on the Record File
							file_write(&file, sizeof(headerhr), headerhr);
							
							//Stop current acquisition if any. Start right acquisition scheme
							ACQ_Stop();
							ACQ_Init(ACQ_MODE_16B_05UV_1000SPS);
							
							//Real_Time_Clock Testing
//							Init_Date_Time(&Actual_Date_Time);
//UNBELIEVABLE !!: THE FORMER INSTRUCTION PRODUCES A BLOCKING OF THE ACQUISITION.
//THIS DOES NOT HAPPEN IN THE HOLTER MODE. THE ACQUISITION RATE IS NOT THE CAUSE
							Get_Date_Time (&Actual_Date_Time);
							NL_Timer= mktime(&Actual_Date_Time);//For testing:
							
							//Prepare New Status for High-Resolution Recording Process
							State=HIGH_RES;
							if (Dur_Code==DC_10MI) Set_Remaining_Time (HR10MI);
							else if (Dur_Code==DC_60MI) Set_Remaining_Time (HR60MI);
							else Set_Remaining_Time (HR10MI);
							Refresh_LCD= 1;
							Beep(3000, 25);
						}
				}
			break;
		case ABOUT:
			if (Refresh_LCD)
				{
					About_Screen();
					Refresh_LCD= 0;
				}
			Buttons = GetPressedButtons();
			if (Buttons & BT_LEFT)
				{
					State= START;
					Refresh_LCD= 1;
				}
			else if (Buttons & BT_RIGHT)
				{
					State= ABOUT;
					Refresh_LCD= 1;
				}
			break;
		case HOLTER:
			if (Study_Finished)
			{
			//Add code to be executed after the ECGSM file was closed and
			//the Stop_Holter_Screen was presented
			//This saves energy consumption (the LCD is not written continuously)
			}
			else if (Record_Ended && !Study_Finished)
			{
				ACQ_Stop();
				if (!Low_Bat) //registro interrumpido x Vbat < 800mV 
				{
					signalBuff = GetRecBuff();
					if ((signalBuff != NULL) && (!Timer_Active2))
					//Timer_Active2 is equivalent to Suspend-Storage
					{file_write(&file, REC_BUFF_LEN, signalBuff);
					file_fclose(&file);
					fs_flushFs( &(efs.myFs) );
					fs_umount( &efs.myFs );
					file_fopen(&file, &efs.myFs, "ecgsm.dat", 'a');
					}
				}
				//ACQ_Stop();//fin registro   
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				fs_umount( &efs.myFs );
				Stop_Holter_Screen();
				Study_Finished= 1;
			
/* x andrea 
// originalmente solo estaba esto, lo comento para probar acciones cdo bat falla
				//Recording Stop
				ACQ_Stop();
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				fs_umount( &efs.myFs );
				Stop_Holter_Screen();
				Study_Finished= 1;
*/ //fin x andrea 
			}
			else if (!Record_Ended && !Study_Finished)
			{
				signalBuff = GetRecBuff();
				if ((signalBuff != NULL) && (!Timer_Active2))
				//Timer_Active2 is equivalent to Suspend-Storage
				{
				//TEST_PIN_Set(); //For testing  
				
				file_write(&file, REC_BUFF_LEN, signalBuff);
				
				//TEST_PIN_Clear(); //For testing  
				
				//The following four instructions are necessary to update the FAT dinamically
				//allowing card removal at any time. The file ECGSM is closed and then
				//reopened in "Appending Mode" 'a' to continue recording
				//Modification added to avoid early worn out of FAT sector of Memory Card
				if (Update_FAT)
					{
					file_fclose(&file);
					fs_flushFs( &(efs.myFs) );
					fs_umount( &efs.myFs );
					file_fopen(&file, &efs.myFs, "ecgsm.dat", 'a');
					Update_FAT=0;
					}
				}
				//The function Get_Remaining_Time() is executed in background, to update
				//the variable Remaining_Time and eventually raise the Flag New_second
				//				Get_Date_Time(&Actual_Date_Time);
				if (New_Second)
					{
					New_Second=0;
					Refresh_LCD=1;
					gmtime_r(&NL_Timer, &Actual_Date_Time);
					//NOTE: The testing timer NL_Timer is used for testing purposes.
					//The proper function should be RTC_GetSeconds(&scnds).
					//NOTE: Processor stalls when executing during acquisition that instruction
					//or 	Get_Date_Time(&Actual_Date_Time);
					if ((!Low_Bat) && (ReadVoltage(4)<900))
					//No former Low_Battery but new Low Battery Voltage
						{
						Low_Bat=1;
						Actual_Config.cf_lowbat= Low_Bat;
						FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));
						}
					}
				if (New_Event)
					{
					New_Event=0;
					Refresh_LCD=1;
					} 
				if (!Down_Screen)
					{
					if (Refresh_LCD)
						{
						Up_Holter_Screen();
						Refresh_LCD= 0;
						}
					}
				else  //Down_Screen
					{
					if (Refresh_LCD)
						{
						Down_Holter_Screen();
						Refresh_LCD= 0;
						}
					if (!Timer_Active)
						{
						Down_Screen= 0;
						Refresh_LCD= 1;
						}
					}
				Buttons = GetPressedButtons();
				if (((Buttons & BT_LEFT)==BT_LEFT) & ((Buttons & BT_RIGHT)==BT_RIGHT))
					//Reverse Screen
					{
					Down_Screen= 1;
					Refresh_LCD= 1;
					Start_Delay(FIVESECS);
					Timer_Active= 1;
					}
				else if (((Buttons & BT_RIGHT)==BT_RIGHT) & ((Buttons & BT_OK)==BT_OK))
					//Suspend Storage Temporarily to Remove the Card
					{
					Refresh_LCD= 1;
					Start_Delay2(FIVESECS);
					Timer_Active2= 1;// impplies Suspend_Storage= 1;
					}
				else if ((Buttons & BT_OK) | (Buttons & BT_LEFT) | (Buttons & BT_RIGHT))
					//Capture Event
					{
					Capture_Event();
					Refresh_LCD= 1;
					Beep(3000, 25);
					}
			}
			break;
		case HIGH_RES:
			if (Study_Finished)
			{
			//Add code to be executed after the ECGSMHR file was closed and
			//the Stop_High_Res_Screen was presented
			//This saves energy consumption (the LCD is not written continuously)
			}
			else if (Record_Ended && !Study_Finished)
			{
				ACQ_Stop();
				if (!Low_Bat) //registro interrumpido x Vbat < 800mV 
				{
					signalBuff = GetRecBuff();
					if ((signalBuff != NULL) && (!Timer_Active2))
					//Timer_Active2 is equivalent to Suspend-Storage
					{file_write(&file, REC_BUFF_LEN, signalBuff);
					file_fclose(&file);
					fs_flushFs( &(efs.myFs) );
					fs_umount( &efs.myFs );
					file_fopen(&file, &efs.myFs, "ecgsm.dat", 'a');
					}
				}
				//ACQ_Stop();//fin registro   
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				fs_umount( &efs.myFs );
				Stop_Holter_Screen();
				Study_Finished= 1;
			
/* x andrea 
// originalmente solo estaba esto, lo comento para probar acciones cdo bat falla
				//Recording Stop
				ACQ_Stop();
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				fs_umount( &efs.myFs );
				Stop_Holter_Screen();
				Study_Finished= 1;
*/ //fin x andrea 
			}
			else if (!Record_Ended && !Study_Finished)
			{
				signalBuff = GetRecBuff();
				if (signalBuff != NULL)
				{
				
				TEST_PIN_Set();
				
				file_write(&file, REC_BUFF_LEN, signalBuff);
				
				TEST_PIN_Clear();
				
				//The following four instructions are necessary to update the FAT dinamically
				//allowing card removal at any time. The file ECGSMHR is closed and then
				//reopened in "Appending Mode" 'a' to continue recording
				if (Update_FAT)
					{
					file_fclose(&file);
					fs_flushFs( &(efs.myFs) );
					fs_umount( &efs.myFs );
					file_fopen(&file, &efs.myFs, "ecgsmhr.dat", 'a');
					Update_FAT=0;
					}
				}
				//The function Get_Remaining_Time() is executed in background, to update
				//the variable Remaining_Time and eventually raise the Flag New_second
 				if (New_Second)
					{
					New_Second=0;
					Refresh_LCD=1;
					gmtime_r(&NL_Timer, &Actual_Date_Time);
					//NOTE: The testing timer NL_Timer is used for testing purposes.
					//The proper function should be RTC_GetSeconds(&scnds).
					//NOTE: Processor stalls when executing during acquisition that instruction
					//or 	Get_Date_Time(&Actual_Date_Time);
					if ((!Low_Bat) && (ReadVoltage(4)<900))
					//No former Low_Battery but new Low Battery Voltage
						{
						Low_Bat=1;
						Actual_Config.cf_lowbat= Low_Bat;
						FLASH_WriteBuff(pFlash_var, &Actual_Config, sizeof(Actual_Config));
						}
					}
				if (Refresh_LCD)
					{
					High_Res_Screen();
					Refresh_LCD= 0;
					}
				Buttons = GetPressedButtons();
				if (Buttons & BT_OK)
					{
					Record_Ended= 1;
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


