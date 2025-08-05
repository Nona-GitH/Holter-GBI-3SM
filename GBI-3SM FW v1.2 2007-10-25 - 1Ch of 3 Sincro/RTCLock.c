#include <inttypes.h>
#include <string.h>
#include <time.h>

//=======================================================================================
// REAL TIME CLOCK FUNCTIONS
//---------------------------------------------------------------------------------------
tm Actual_Date_Time;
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
//  Function Name       : Get_Date_Time
//  Object              : Loads a Date_Time Array with the current Date Time obtained
//						  from the function gmtimer_r applied to the RTC seconds picked up
//						  from the HW RTClock. The info involves year, month, day, weekday,
//						  hour, min and sec
//  Input Parameters    : Date_Time Arrau Address
//  Output Parameters   : The Actual_Date_time array becomes updated.
//---------------------------------------------------------------------------------------
void Get_Date_Time (tm *Date_Time)
{
uint32_t seconds;
RTC_GetSeconds(&seconds);
gmtime_r(&seconds, &Date_Time);
}
//---------------------------------------------------------------------------------------
//  Function Name       : Set_Date_Time
//  Object              : Updates the HW RTClock seconds counter with the informaton provided
//						  from the mktime function applied to a Date_Time Array passed as input.
//  Input Parameters    : Date_Time Arrau Address
//  Output Parameters   : The HW RTClock seconds counter becomes updated
//---------------------------------------------------------------------------------------
void Set_Date_Time (tm *Date_Time)
{
uint32_t seconds;
seconds= mktime(&DateTime);
RTC_SetSeconds(&seconds);
}
//---------------------------------------------------------------------------------------
//  Function Name       : Make_Date_String
//  Object              : Generates the Date String to be printed from a Date_Time Array passed
//  Input Parameters    : Date_Time Array Address
//  Output Parameters   : 
//---------------------------------------------------------------------------------------
void Make_Date_String (tm *Date_Time)
{
}
GBUFF_SetFont(font3);
	GBUFF_PutText_xy("Tuesday  June 06, 2006", 0, 12);
	GBUFF_SetFont(font8);
	GBUFF_PutText_xy("4:01:55 PM", 0, 25);









//---------------------------------------------------------------------------------------
//  Function Name       : Update_Time
//  Object              : Updates a DateTime Array from the RTC seconds picked up from the
//						  from the RTClock. The update involves year, month, day, weekday,
//						  hour, min and sec
//  Input Parameters    : DateTime Array Address
//  Output Parameters   : none. The DateTime array becomes updated.
//---------------------------------------------------------------------------------------
void Update_Time (DateTimeArray *DateTime)
{
	uint32_t seconds, temp;
	int ye1, mo1, da1, we1, ho1, mi1, se1;
	RTC_GetSeconds(&seconds);
	temp= seconds - (*DateTime).RefRTCSecs;
	//Reference RTC Seconds Update
	(*DateTime).RefRTCSecs= seconds;
	//Hour, min, sec Update
	se1 = (*DateTime).sec + temp;
	(*DateTime).sec = se1 % 60;
	mi1 = se1 / 60 + (*DateTime).min;
	(*DateTime).min = mi1 % 60;
	ho1 = mi1 / 60 + (*DateTime).hour;
	(*DateTime).hour = ho1 % 24;
	//WeekDay Update
	(*DateTime).weekday = ((ho1/24) + (*DateTime).weekday) % 7;
	//Day, Month, Year Update
	if ((ho1/24)>30) {(*DateTime).day= 1; (*DateTime).month= 1; (*DateTime).year= 2007;}
	//if recorder was more than 30 days inactive, the date is set to January 1st, 2007
	else
	{
		da1 = ho1 / 24 + (*DateTime).day;
		mo1 = (*DateTime).month;
		switch (mo1)
		{
		case 2:
			if (da1 <= 28) {(*DateTime).day = da1;} //Updte day only
			if ((da1>28) && (da1<=58)) {(*DateTime).day = da1 - 30;(*DateTime).month = 3;}
			//Update day. Next month is March. Year does not change
			if (da1>58) {(*DateTime).day= 1; (*DateTime).month= 1;(*DateTime).year= 2007;}
			//Error condition. The date becomes January 1st, 2007.
			break;
		case 4:
		case 6:
		case 9:
		case 11:
			if (da1<=30) {(*DateTime).day = da1;} //Updte day only
			if ((da1>30) && (da1<=60)) {(*DateTime).day = da1 - 30; ((*DateTime).month)++;}
			//Update day and month. Year does not change
			if (da1>60) {(*DateTime).day= 1; (*DateTime).month= 1; (*DateTime).year= 2007;}
			//Error condition. The date becomes January 1st, 2007.
			break;
		case 1:
		case 3:
		case 5:
		case 7:
		case 8:
		case 10:
			if (da1<=31) {(*DateTime).day = da1;} //Updte day only
			if ((da1>31) && (da1<=61)) {(*DateTime).day = da1 - 30; ((*DateTime).month)++;}
			//Update day and month. Year does not change
			if (da1>61) {(*DateTime).day= 1; (*DateTime).month= 1; (*DateTime).year= 2007;}
			//Error condition. The date becomes January 1st, 2007.
			break;
		case 12:
			if (da1<=31) {(*DateTime).day = da1;} //Updte day only
			if ((da1>31) && (da1<=61)) {
				(*DateTime).day = da1 - 30; ((*DateTime).month)= 1;((*DateTime).year)++;}
			//Update day. New month is January. Year do changes
			if (da1>61) {(*DateTime).day= 1; (*DateTime).month= 1; (*DateTime).year= 2007;}
			//Error condition. The date becomes January 1st, 2007.
			break;
		default:
			(*DateTime).day= 1; (*DateTime).month= 1; (*DateTime).year= 2007;
			//Error condition. The date becomes January 1st, 2007.break;
			break;
		}
	}
}

//---------------------------------------------------------------------------------------
//  Function Name       : Initialize_Time
//  Object              : Initialize a DateTime Array with the Date: Monday January 1st, 2007
//						  and the time 08:00:00, and the RTCSecs passed
//  Input Parameters    : DateTime Array Address
//  Output Parameters   : none. The DateTime array becomes updated.
//---------------------------------------------------------------------------------------
void Initialize_Time (DateTimeArray *DateTime, uint32_t sec)
{
	//Reference RTC Seconds Initialization
	(*DateTime).RefRTCSecs= sec;
	//Time Initialization
	(*DateTime).sec = 0;
	(*DateTime).min = 0;
	(*DateTime).hour = 8;
	//Date Initialization
	(*DateTime).weekday = 1; //MOnday
	(*DateTime).day = 1; //Day
	(*DateTime).month = 1; //Month
	(*DateTime).year = 2007; //Year
}
// FIN DE FUNCIONES ASOCIADAS AL RELOJ DE TIEMPO REAL ===================================
