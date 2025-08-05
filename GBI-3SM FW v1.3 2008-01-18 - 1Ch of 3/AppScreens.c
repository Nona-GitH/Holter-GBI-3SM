#include <inttypes.h>
#include <string.h>
#include "efs.h"
#include <gbuff.h>
//#include <buttons.h>
#include <appdecl.h>
#include <screendecl.h>
#include <time.h>
	
const uint8_t image1[] = 
#include "logogbi.c"
const uint8_t image2[] = 
#include "ecg.c"

const uint8_t font1[]= 
#include "MSSansSerif8.c"
const uint8_t font2[]= 
#include "MSSansSerif8b.c"
const uint8_t font3[]= 
#include "Arial8e.c"
const uint8_t font4[]= 
#include "Arial8be.c"
const uint8_t font5[]= 
#include "Arial10.c"
const uint8_t font6[]= 
#include "Arial10b.c"
const uint8_t font7[]= 
#include "Arial12.c"
const uint8_t font8[]= 
#include "Arial12b.c"

EmbeddedFileSystem efs;
EmbeddedFile file;

//ASCII codes of Special Characters
//SPANISH:		á:160	é: 130	í: 161	ó: 162	ú: 163	ñ: 164	Ñ: 165
//Portuguese:	ã:198	Ã: 199	õ: 228	Õ: 229	ç: 135	Ç: 128 	ê: 136 	Ê: 210


//----------------------------------------------------------------------------------------
//VERY IMPORTANT: if the actual string size is N, the length of the string declared in the
//array MUST BE N+1, at least. Otherwise, there will be an error on the string presented on
//the LCD. This is caused by the GBUFF_PUT_XY function, that accepts strings ended with
//the NULL character (0x00). Therefore, it is mandatory that every string of the arrays
//be shorter than the space allocated for it.
//----------------------------------------------------------------------------------------
char text[NLANGUAGE][N_Screens][25] =
{
	{"Pat.ID", "CH1", "CH2", "CH3", "Settings", "DateTime",  "Start", "About"	},
	{"Ident",   "C1",  "C2",  "C3",  "Ajustes",  "DiaHora", "Inicio", "Equipo"	},
	{"Ident",   "C1",  "C2",  "C3",   "Config", "DataHora", "Inicio", "Equipo"	}
};
#define PatID_m	0
#define CH1_m	1
#define CH2_m	2
#define CH3_m	3
#define Settings_m	4
#define Date_Time_m	5
#define Start_m	6
#define About_m	7

char mess[NLANGUAGE][56][25] =
{
//ENGLISH
	{
	//Messages 0 to 7	
	"Press OK to Record or", "48 hours", "72 hours", "Checking File System",
	"File System Error.", "Check memory card", "and Start again.", "File Open Error.    ",
	//Messages 8 to 15
	"File System OK.", "ECG File Open OK.", " wait", "  ",
	"Getting Ready to Start", "Recording ECG.", "Mode:", "60 Minutes",
	//Messages 16 to 23
	"Language:", "Press OK to select", "English", "Español", "Portugues",
	"Duration:", "24 hours", "10 minutes",
	//Messages 24 to 31
	"Time remaining: ", "Last Event at:", "RECORDING ENDED", "Press OK to Stop",
	"YOU CAN REMOVE THE", "MEMORY CARD SAFELY.","Press OK to quit"," ",
	//Messages 32 to 39
	"HOLTER-24hours", "HOLTER-48hours", "HOLTER-72hours", "HIGH RES. 10min",
	"HIGH RES. 60min", "Press OK to change", "RECORDING HALTED", " ",
	//Messages 40 to 47
	"Low Battery Detected", "REPLACE BATTERY", "Study not analyzed.", "Press continue to erase",
	"Remove memory card", "and process study or", "insert a new card.", " ",
	//Messages 48 to 55
	"Pacemaker - 24 hours", "Pacemaker - 48 hours", " Pacemaker - 72 hours", 
	"Pacemaker detection in", "channel: ", "Selected Channel", " ", " "
	},
//SPANISH
	{
	//Messages 0 to 7	
	"Oprima OK para Grabar","48 horas", "72 horas", "Verificando Sistema",
	"Error en Sistema.", "Controle la memoria", "y comience de nuevo", "Error en Archivo.   ",
	//Messages 8 to 15
	"Sist. Archivo Bien.", "Archivo ECG Bien.", " o aguarde", " ",
	"Preparandose para la    ", "grabación de ECG.      ", "Modo:", "60 Minutos",
	//Messages 16 to 23
	"Idioma:", "Oprima OK p/ Opción", "English", "Español", "Portugues",
	"Duracion:", "24 horas", "10 minutos",
	//Messages 24 to 31
	"Tiempo restante:", "Ultimo Evento:", "FIN DE GRABACION", "Oprima OK p/ Parar",
	"PUEDE RETIRAR LA", "TARJETA DE MEMORIA.","Oprima OK p/ Salir"," ",
	//Messages 32 to 39
	"HOLTER-24horas", "HOLTER-48horas", "HOLTER-72horas", "ALTA RES. 10min",
	"ALTA RES. 60min", "Oprima OK p/ cambiar", "GRABACION DETENIDA", " ",
	//Messages 40 to 47
	"Baja Batería Detectada", "REEMPLAZAR BATERIA", "Estudio sin procesar.", "Si continúa se borrará",
	"Retire la tarjeta y", "procese el estudio o", "inserte nueva tarjeta", " ",
	//Messages 48 to 55
	"Marcapasos - 24 horas", "Marcapasos - 48 horas", "Marcapasos - 72 horas", 
	"Detección de Marcapasos", "en canal: ", "Canal Seleccionado", " ", " "
	},
//PORTUGUESE
	{
	//Messages 0 to 7	
	"Aperte OK para Gravar","48 horas", "72 horas", "Testando Sistema",
	"Erro em Sistema.", "Teste a memoria", "e comence de novo.", "Erro em Arquivo.",
	//Messages 8 to 15
	"Sist. Arquivo Bem.", "Arquivo ECG Bem.", "ou aguarde", " ",
	"Preparandose para a     ", "gravação de ECG.       ", "Modo:", "60 Minutos",
	//Messages 16 to 23
	"Lenguagem:", "Aperte OK para Opção", "English", "Español", "Portugues",
	"Duração:", "24 horas", "10 minutos",
	//Messages 24 to 31
	"Tempo restante;", "Ultimo Evento:", "FIM DE GRAVAÇÃO", "Aperte OK para Parar",
	"VOÇÊ PODE TIRAR", "A CARTÃO DE MEMORIA","Aperte OK para Sair"," ",
	//Messages 32 to 39
	"HOLTER-24horas", "HOLTER-48horas", "HOLTER-72horas", "ALTA RES. 10min",
	"ALTA RES. 60min", "Aperte OK p/ mudar", "GRAVAÇÃO ANULADA", " ",
	//Messages 40 to 47
	"Baixa Bateria Detectada", "TROCAR BATERIA", "Exame não processado.", "Se continuar vai apagar",
	"Retire o cartão e", "processe o exame ou", "coloque novo cartão", " ",
	//Messages 48 to 55
	"Marcapasso - 24 horas", "Marcapasso - 48 horas", "Marcapasso - 72 horas", 
	"Detecção de Marcapasso", "no canal: ", "Canal Selecionado", " ", " "
	}
};
//Message Length up to 21 characters for font ARIAL8
//Message Length up to 20 characters for font ARIAL8B
//Messages on pre-recording screens (m: 0 to 15)
#define Start_Recording_m 0
#define T48hr_m 1
#define T72hr_m 2
#define SystemCheck_m 3
#define SystemError1a_m 4
#define SystemError1b_m 5
#define SystemError1c_m 6
#define SystemError2_m 7
#define SystemOK1_m 8
#define SystemOK2_m 9
#define StartRecWait_m 10
#define StartWait1_m 12
#define StartWait2_m 13
#define Mode_m 14
#define T60m_m 15
#define Language_m 16
#define SelectOption_m 17
#define English_m 18
#define Spanish_m 19
#define Portuguese_m 20
#define Duration_m 21
#define T24hr_m 22
#define T10m_m 23
//Messages during Recording (m: 24 to 31)
#define TimeRemaining_m 24
#define LastEventAt_m 25
#define RecordingFinished_m 26
#define StopRecording_m 27
#define RemoveCard1_m 28
#define RemoveCard2_m 29
#define OKtoQuit_m 30
//Configuration Parameter Values Messages (m: 32 to 39)
#define Holter24hr_m 32
#define Holter48hr_m 33
#define Holter72hr_m 34
#define HighRes10m_m 35
#define HighRes60m_m 36
#define IDModif_m 37
// Low Battery Messages
#define HaltRecording_m 38
#define LowBattery_m 40
#define ReplaceBattery_m 41
//Messages at insert fully SD
#define Full_SD_1 42
#define Full_SD_2 43
#define ChangeSD_1 44
#define ChangeSD_2 45
#define ChangeSD_3 46
//Pacemaker Detect Messages
#define PaceMaker24hr_m 48
#define PaceMaker48hr_m 49
#define PaceMaker72hr_m 50
#define PMChDetect_a_m 	51
#define PMChDetect_b_m 	52
#define PMChSelected_m 	53

char shortm [NLANGUAGE][10][13] =
{
//ENGLISH
	{
	//Messages 0 to 9	
	"Cancel", "Enter", "HOLTER", "HIGH RES.", "Pat. ID:", "Name:", "Back", "Continue","PACEMAKER"/*,"HIGH RES.+PM"*/
	},
//SPANISH
	{
	//Messages 0 to 9	
	"Cancelar","Aceptar", "HOLTER", "HIGH RES.", "ID Pac.:", "Nombre:", "Atrás", "Continuar","MARCAPASOS"/*,"HIGH RES.+PM"*/
	},
//PORTUGUESE
	{
	//Messages 0 to 9	
	"Cancelar","Aceitar", "HOLTER", "HIGH RES.", "ID Pac.:", "Nome:", "Atras", "Continuar","MARCAPASSO"/*,"HIGH RES.+PM"*/
	}
};
//Message Length up to 10 characters for font ARIAL8
//Message Length up to 10 characters for font ARIAL8B
#define Cancel_sm 0
#define Enter_sm 1
#define Holter_sm 2
#define HighRes_sm 3
#define PID_sm	4
#define PName_sm 5
#define Back_sm 6
#define Continue_sm 7
#define Pacemaker_sm 8
//#define HighResPM_sm 9


char wday_text [NLANGUAGE][7][12] =
{
	{"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
	{"Domingo","Lunes", "Martes", "Miércoles", "Jueves", "Viernes", "Sábado"},
	{"Domingo","2da Fêra", "3ça Fêra", "4ta Fêra", "5ta Fêra", "6ta Fêra", "Sabado"}
};
#define Sunday_t	0
#define Monday_t	1
#define Tuesday_t	2
#define Wednesday_t	3
#define Thursday_t	4
#define Friday_t	5
#define Saturday_t	6

char month_text [NLANGUAGE][12][12] =
{
	{"January", "February", "March", "April", "May", "June",
	 "July", "August", "September", "October", "November", "December"},
	{"Enero","Febrero", "Marzo", "Abril", "Mayo", "Junio",
	 "Julio", "Agosto", "Setiembre", "Octubre", "Noviembre", "Diciembre"},
	{"Janeiro","Fevereiro", "Março", "Abril", "Maio", "Junho",
	 "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"}
};
#define January_t	0
#define February_t	1
#define March_t		2
#define April_t		3
#define May_t	4
#define June_t	5
#define July_t	6
#define August_t	7
#define September_t	8
#define October_t	9
#define November_t	10
#define	December_t	12

char device_data [NLANGUAGE] [4] [27] =
{
	{"GALIX GBI-3SM", "Ambulatory ECG Recorder " ,"Version HW:"," SW:"},
	{"GALIX GBI-3SM", "Grab. de ECG Ambulatorio" ,"Versión HW:"," SW:"},
	{"GALIX GBI-3SM", "Grav. de ECG Ambulatorio", "Versão HW:" ," SW:"}
};
#define DeviceName 0
#define DeviceDescription 1
#define Device_HW_Version 2
#define Device_FW_Version 3

//External Variables and constants for Application Module
extern int state, Mode, Dur_Code;
extern int Lang;
extern char Device_HWV[4],Device_FWV[4];
extern unsigned char PMDetect, PMChannel;
extern unsigned char Timer_Active2, DT_Param, SET_Param, ID_Param, SD_Param, ESD_Param, Event_List;
extern uint32_t Remaining_Time;
extern tm Actual_Date_Time, Temp_Date_Time, Event_Date_Time;
extern cfg Actual_Config, Temp_Config;
//Strings corresponding to Patient ID, Surname and Name
extern char id_str[ID_LENGTH], temp_id_str[ID_LENGTH], su_str[NAME_LENGTH], na_str[NAME_LENGTH];
 
//=====NUMBER TO CHARACTERS CONVERSION FUNCTIONS ========================================
//*--------------------------------------------------------------------------------------
//* Function Name       : Integer to ASCII
//* Object              : to turn an integer into a string of characters
//* Input Parameters    : pointer to string, integer value
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void itoa(char * str, uint32_t val)
{
	char *ptr = str, aux;
	do{
		*str++ = val % 10 + '0';
		val /= 10;
	}while(val != 0);
	*str-- = 0;
	while(str > ptr){
		aux = *ptr;
		*ptr++ = *str;
		*str-- = aux;
	}
}
//--------------------------------------------------------------------------------------
// Function Name       : Time to ASCII
// Object              : to turn a count of seconds (integer) into a string of characters
//						 representing hh:mm:ss
// Input Parameters    : pointer to string, integer value
// Output Parameters   : none.
// The variable val must be smaller than 324000 (90hrs)
//--------------------------------------------------------------------------------------
void Time_to_Ascii (char * str, uint32_t val)
{
	unsigned char hr, min, sec;
	hr= val / 3600;
	min= (val % 3600) / 60;
	sec= (val % 3600) % 60;
	*str++ = hr / 10 + '0';
	*str++ = hr % 10 + '0';
	*str++ = ':';
	*str++ = min / 10 + '0';
	*str++ = min % 10 + '0';
	*str++ = ':';
	*str++ = sec / 10 + '0';
	*str++ = sec % 10 + '0';
	*str=0;//Null Character to terminate the string
}
//--------------------------------------------------------------------------------------
// Function Name       : RTime to ASCII
// Object              : to turn a Real Time Data into a string of characters
//						 representing hh:mm:ss
// Input Parameters    : pointer to string, Date_Time Structure
// Output Parameters   : none.
//--------------------------------------------------------------------------------------
void RTime_to_Ascii (char * str, tm *DT)
{
	unsigned char hr, min, sec;
	hr= (*DT).tm_hour;
	min= (*DT).tm_min;
	sec= (*DT).tm_sec;
	*str++ = hr / 10 + '0';
	*str++ = hr % 10 + '0';
	*str++ = ':';
	*str++ = min / 10 + '0';
	*str++ = min % 10 + '0';
	*str++ = ':';
	*str++ = sec / 10 + '0';
	*str++ = sec % 10 + '0';
	*str=0;//Null character to terminate the string
}
//--------------------------------------------------------------------------------------
//IMPORTANT: It seems to be that the compiler can NOT handle more than three pointers
//passed as Input Parameters of a function. Take it into account. No mistake is reported,
//but function appears to work wrongly.
//--------------------------------------------------------------------------------------
// Function Name       : RTime to ASCII Hour, Minute and Seconds
// Object              : to turn a Real Time Data into three independent strings of characters
//						 representing hh , mm and ss
// Input Parameters    : pointers to strings, Date_Time Structure
// Output Parameters   : none.
//--------------------------------------------------------------------------------------
void RTime_to_MiSe (char * mi, char *se, tm *DT)
{
	unsigned char min, sec;
	min= (*DT).tm_min;
	sec= (*DT).tm_sec;
	*mi++ = min / 10 + '0';
	*mi++ = min % 10 + '0';
	*mi = 0;//Null character to terminate the string
	*se++ = sec / 10 + '0';
	*se++ = sec % 10 + '0';
	*se = 0;//Null character to terminate the string
}
void RTime_to_Ho (char * ho, tm *DT)
{
	unsigned char hr;
	hr= (*DT).tm_hour;
	*ho++ = hr / 10 + '0';
	*ho++ = hr % 10 + '0';
//	*h++= '1';
//	*h++= '0';
	*ho = 0;//Null character to terminate the string
}
//=====END OF NUMBER TO CHARACTERS CONVERSION FUNCTIONS =================================

// TEST SCREENS ========================================================================= 
void Test_Screen3Num(char *str, char *val1, char *val2, char *val3)
{	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(str, BUFF_WITH/2, 5);
	
	char v1[10];
	itoa(v1,val1);
	GBUFF_PutText_xy(v1, 10, 45);
	
	char v2[10];
	itoa(v2,val2);
	GBUFF_PutText_xy(v2, 20, 45);

	char v3[10];
	itoa(v3,val3);
	GBUFF_PutText_xy(v3, 30, 45);

	GBUFF_ActDisplay();
	wait (300);
}

void Test_Screen1Num(char *str, char *val1)
{	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	
	GBUFF_SetTextAlign(TA_H_MID);
	
	GBUFF_PutText_xy_2(str, BUFF_WITH/2, 5);
	
	char v1[10];
	itoa(v1,val1);
	GBUFF_PutText_xy_2(v1,BUFF_WITH/2, 45);
	
	GBUFF_ActDisplay();
	wait (300);
}

void Test_Screen2Str(char *str1, char *str2)
{	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(str1, BUFF_WITH/2, 5);
	GBUFF_PutText_xy_2(str2, BUFF_WITH/2, 45);
	GBUFF_ActDisplay();
	wait (300);
}
void Test_Screen1Str(char *str)
{	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(str, BUFF_WITH/2, 25);
	GBUFF_ActDisplay();
	//wait (300);
}
// END TEST SCREENS ===================================================================== 
//*--------------------------------------------------------------------------------------
//* Function Name       : Initialization Screen
//* Object              : Screen Sequence after Power Up
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Init_Screen (void)
{
	GBUFF_SetNumberScreens(N_Screens);// agregado por Andrea 

	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_PutWin32Bmp(image1, 0, 0);
	GBUFF_ActDisplay();
	wait (200);
	GBUFF_PutWin32Bmp(image2, 0, 0);
	GBUFF_Set_xy(0,0);
	GBUFF_RectTo(127,63);
	GBUFF_Set_xy(2,2);
	GBUFF_RectTo(125,61);
	GBUFF_SetFont(font1);
	GBUFF_PutText_xy("GBI-3SM", 5, 47);
	GBUFF_ActDisplay();
	wait (200);
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Low_Bat_Screen1
//* Object              : Screen indicating Low_Bat condition and bad battery.
//*						  Battery Replacement required.
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Low_Bat_Screen1(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_Set_xy(0,0);
	GBUFF_RectTo(127,63);
	GBUFF_Set_xy(2,2);
	GBUFF_RectTo(125,61);
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess[Lang][LowBattery_m],BUFF_WITH/2, 15);
	GBUFF_PutText_xy_2(mess[Lang][ReplaceBattery_m],BUFF_WITH/2, 32);
	GBUFF_ActDisplay();
	//Note: This is an abortive message. There must be an infinite loop in the
	//Application Module
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Low_Bat_Screen2
//* Object              : Screen indicating RECORDING ENDED by former Low_Bat condition 
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Low_Bat_Screen2(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_Set_xy(0,0);
	GBUFF_RectTo(LCD_WITH,LCD_HEIGTH);
	GBUFF_Set_xy(2,2);
	GBUFF_RectTo(LCD_WITH-2,LCD_HEIGTH-2);
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess[Lang][HaltRecording_m],(BUFF_WITH/2), 15);
	GBUFF_PutText_xy_2(mess[Lang][LowBattery_m], BUFF_WITH/2, 32);
	GBUFF_ActDisplay();
	//Note: This is an abortive message. There must be an infinite loop in the
	//Application Module
}
//*--------------------------------------------------------------------------------------
//* Function Name       : File System Check Screen
//* Object              : Screen after Initialization Screen
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void FS_Check_Screen (void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_Set_xy(0,0);
	GBUFF_RectTo(127,63);
	GBUFF_Set_xy(2,2);
	GBUFF_RectTo(125,61);
	GBUFF_SetFont(font1);
	GBUFF_PutText_xy(mess[Lang][SystemCheck_m], 3, 5);
	GBUFF_ActDisplay();
	wait (100);
}
//*--------------------------------------------------------------------------------------
//* Function Name       : File System Error 1 Screen
//* Object              : Screen showing Error in System File
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void FS_Error1_Screen (void)
{	
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_Set_xy(0,0);
	GBUFF_RectTo(127,63);
	GBUFF_Set_xy(2,2);
	GBUFF_RectTo(125,61);
	GBUFF_SetFont(font1);
	GBUFF_PutText_xy(mess[Lang][SystemError1a_m], 5, 12);
	GBUFF_PutText_xy(mess[Lang][SystemError1b_m], 5, 25);
	GBUFF_PutText_xy(mess[Lang][SystemError1c_m], 5, 38);
	GBUFF_ActDisplay();
	//An infinite wait follows
}
//*--------------------------------------------------------------------------------------
//* Function Name       : File System Error 2 Screen
//* Object              : Screen showing File Error in Start Screen
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void FS_Error2_Screen (void)
{
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [SystemError1b_m], 0, 12);
	GBUFF_PutText_xy(mess [Lang] [SystemError1c_m], 0, 25);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy(mess [Lang] [SystemError2_m], 0, 50);
	GBUFF_ActDisplay();
	//An infinite wait follows
}
//*--------------------------------------------------------------------------------------
//* Function Name       : File System OK Screen
//* Object              : Screen showing Error in System File
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void FS_OK_Screen (void)
{
	GBUFF_PutText_xy(mess[Lang][SystemOK1_m], 5, 31);
	GBUFF_PutText_xy(mess[Lang][SystemOK2_m], 5, 44);
	GBUFF_ActDisplay();
	wait (200);
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Secure Digital Memory Card is Full 
//* Object              : Warning Screen showing SD have a study not processed 
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void Full_SD_Screen (void)
{	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_Set_xy(0,0);
	GBUFF_RectTo(127,63);
	GBUFF_Set_xy(2,2);
	GBUFF_RectTo(125,61);
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess[Lang][Full_SD_1], 4, 4);
	GBUFF_PutText_xy(mess[Lang][Full_SD_2], 4, 17);
	//Print Cancel
	if (SD_Param==0) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Cancel_sm], 4, 30);
	//Print Enter
	if (SD_Param==1) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Continue_sm], 55, 30);
	//Print Press OK to select
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess[Lang][SelectOption_m],BUFF_WITH/2, 44);
	//GBUFF_PutText_xy(mess [Lang] [SelectOption_m], 4, 44);
	GBUFF_ActDisplay();
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Change Secure Digital Memory Card
//* Object              : Screen indicating required replace of SD 
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void ChangeSD_Screen(void)
{	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_Set_xy(0,0);
	GBUFF_RectTo(127,63);
	GBUFF_Set_xy(2,2);
	GBUFF_RectTo(125,61);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy(mess[Lang][ChangeSD_1], 4, 5);
	GBUFF_PutText_xy(mess[Lang][ChangeSD_2], 4, 18);
	GBUFF_PutText_xy(mess[Lang][ChangeSD_3], 4, 31);
	GBUFF_ActDisplay();
	//Note: This is an abortive message. There must be an infinite loop in the
	//Application Module
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Draw_ECG
//* Object              : to depict the ECG on the screen
//* Input Parameters    : value to show in sequence, indications for a new trace
//* Output Parameters   : 
// El display tiene 128 x 64 dots 
// el titulo de la pantalla usa 8 lineas, despues de dejan 6 sin usar => el área para 
// la graica del ECG tiene 50 lineas disponibles, 25 datos positivos y 25 negativos
// el cero de grafico de ECG estaría entonces en la linea 8+6+25=39 (38 contando desde 0) 
//
// La primera vez que se llama a esta funcion star_Trace=1 => grafico el 1er punto con
// GBUFF_Set_xy(x,y) e incremento X
// Si X < 128 => trace_end=0
// sino (se grafico toda la pantalla) => trace_end=1 y X=0
// 
// por lo tanto hasta q X=128, esta funcion devuelve trace_end=0 y cada vez q se la llama
// x>0 y se llama a funcion GBUFF_LineTo(x,y) para unir los puntos del grafico.
//
// Antes de salir de esta funcion se llama a GBUFF_ActDisplay para actualizar el display.
//
//
//*--------------------------------------------------------------------------------------
unsigned char Draw_ECG (int val, int Start_Trace)
{
	static int x=0;
	unsigned char trace_end=0;
	val = val/64;
	if (val < -25) val = -25;
	if (val >  24) val =  24;
	uint8_t y = 38 - val;
	if (Start_Trace) x=0;
	if(x == 0)
		GBUFF_Set_xy(x,y);
	else
		GBUFF_LineTo(x,y);
	trace_end=0;
	if(++x >= 128){
		x = 0;
		trace_end= 1;
	}
	GBUFF_ActDisplay();
	return (trace_end);
}
//Screen Functions
//*--------------------------------------------------------------------------------------
//* Function Name       : Screen Functions
//* Object              : LCD-Sheet-dependent Screen
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
void PatID_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][PatID_m], PatID_m);
	
	//Main Body
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang][PID_sm], 0, 12);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy(id_str, 46, 12);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy(su_str, 0, 25);
	GBUFF_PutText_xy(na_str, 0, 38);
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess[Lang][IDModif_m],BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [IDModif_m], 0, 50);
	GBUFF_ActDisplay();
}
/*Example of FONTS. KEEP IT ====================================
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy("Linea 2: gGyYjJ de texto LCD", 0, 12);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy("Linea 3: gGyYjJ de texto LCD", 0, 25);
	GBUFF_SetFont(font8);
	GBUFF_PutText_xy("Linea 4: gGyYjJ de texto LCD", 0, 38);
	//GBUFF_SetFont(font4);
	//GBUFF_PutText_xy("Linea 5: gGyYjJ de texto LCD", 0, 51);
	GBUFF_ActDisplay();
=================================================================*/
void PatID_Param_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][PatID_m], PatID_m);
	
	//Main Body
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	//Print "0"
	if (ID_Param==0) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("0",17, 12);
	//Print "1"
	if (ID_Param==1) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("1",27, 12);
	//Print "2"
	if (ID_Param==2) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("2", 37, 12);
	//Print "3"
	if (ID_Param==3) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("3", 47, 12);
	//Print "4"
	if (ID_Param==4) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("4", 57, 12);
	//Print "5"
	if (ID_Param==5) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("5", 67, 12);
	//Print "6"
	if (ID_Param==6) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("6", 77, 12);
	//Print "7"
	if (ID_Param==7) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("7", 87, 12);
	//Print "8"
	if (ID_Param==8) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("8", 97, 12);
	//Print "9"
	if (ID_Param==9) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy("9", 107, 12);
	//Print Cancel
	if (ID_Param==10) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Cancel_sm], 0, 24);
	//Print Enter
	if (ID_Param==11) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Enter_sm], 49, 24);
	//Print Back
	if (ID_Param==12) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Back_sm], 92, 24);
	//New Patient ID
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang][PID_sm], 0, 37);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy(temp_id_str, 45, 37);
	//Print Press OK to select
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess[Lang][SelectOption_m],BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [SelectOption_m], 0, 50);
	GBUFF_ActDisplay();
}

void CH1_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][CH1_m], CH1_m);
	
	//Main Body
	/*GBUFF_SetFont(font3);
	GBUFF_PutText_xy("Linea 2: gGyYjJ de texto LCD", 0, 12);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy("Linea 3: gGyYjJ de texto LCD", 0, 25);
	GBUFF_SetFont(font8);
	GBUFF_PutText_xy("Linea 4: gGyYjJ de texto LCD", 0, 38);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy("Linea 5: gGyYjJ de texto LCD", 0, 51);*/
	GBUFF_ActDisplay();
}
void CH2_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][CH2_m], CH2_m);
	
	//Main Body
	/*GBUFF_SetFont(font3);
	GBUFF_PutText_xy("Linea 2: gGyYjJ de texto LCD", 0, 12);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy("Linea 3: gGyYjJ de texto LCD", 0, 25);
	GBUFF_SetFont(font8);
	GBUFF_PutText_xy("Linea 4: gGyYjJ de texto LCD", 0, 38);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy("Linea 5: gGyYjJ de texto LCD", 0, 51);*/
	GBUFF_ActDisplay();
}
void CH3_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][CH3_m], CH3_m);
	
	//Main Body
	/*GBUFF_SetFont(font3);
	GBUFF_PutText_xy("Linea 2: gGyYjJ de texto LCD", 0, 12);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy("Linea 3: gGyYjJ de texto LCD", 0, 25);
	GBUFF_SetFont(font8);
	GBUFF_PutText_xy("Linea 4: gGyYjJ de texto LCD", 0, 38);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy("Linea 5: gGyYjJ de texto LCD", 0, 51);*/
	GBUFF_ActDisplay();
}

void Settings_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][Settings_m], Settings_m);
	
	//Main Body
	//Mode Option
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [Mode_m], 0, 12);
	GBUFF_SetFont(font4);
	if (Actual_Config.cf_mode==MO_HIGH_RES) GBUFF_PutText_xy(shortm [Lang] [HighRes_sm], 30, 12);
	else if (Actual_Config.cf_mode==MO_HOLTER) GBUFF_PutText_xy(shortm [Lang] [Holter_sm], 30, 12);
	//else if (Actual_Config.cf_mode==MO_HIGH_RES_PM) GBUFF_PutText_xy(shortm [Lang] [HighResPM_sm], 30, 12);
	else if (Actual_Config.cf_mode==MO_HOLTER_PM) GBUFF_PutText_xy(shortm [Lang] [Pacemaker_sm], 30, 12);
	
	//Record Duration Option
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [Duration_m], 0, 25);
	GBUFF_SetFont(font4);
	
	//if ((Actual_Config.cf_mode==MO_HIGH_RES)||(Actual_Config.cf_mode==MO_HIGH_RES_PM))
	if (Actual_Config.cf_mode==MO_HIGH_RES)
	{	if (Actual_Config.cf_dcode==DC_10MI) GBUFF_PutText_xy(mess [Lang] [T10m_m], 50, 25);
		else GBUFF_PutText_xy(mess [Lang] [T60m_m], 50, 25);// Dur_Code  = 4 (Dc_60MI)
	}
	else //Mode should be MO_HOLTER or MO_HOLTER_PM
	{	if (Actual_Config.cf_dcode==DC_24HR) GBUFF_PutText_xy(mess [Lang] [T24hr_m], 50, 25);
		else if (Actual_Config.cf_dcode==DC_48HR) GBUFF_PutText_xy(mess [Lang] [T48hr_m], 50, 25);
		else GBUFF_PutText_xy(mess [Lang] [T72hr_m], 50, 25);// Dur_Code  = 2 (DC_72HR)
	}
	
	//Language Option
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [Language_m], 0, 38);
	GBUFF_SetFont(font4);
	if (Actual_Config.cf_lang==PORTUGUESE)
		GBUFF_PutText_xy(mess [Lang] [Portuguese_m],60, 38);
	else if (Actual_Config.cf_lang==SPANISH)
		GBUFF_PutText_xy(mess [Lang] [Spanish_m],60, 38);
	else //Lang==0 or others
		GBUFF_PutText_xy(mess [Lang] [English_m],60, 38);
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess[Lang][SelectOption_m],BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [SelectOption_m], 0, 50);
	GBUFF_ActDisplay();
}		

void Settings_Param_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][Settings_m], Settings_m);
	
	//Main Body
	//Mode Option
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [Mode_m], 0, 12);
	
	if (SET_Param==0) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	
	if (Temp_Config.cf_mode==MO_HIGH_RES) GBUFF_PutText_xy(shortm [Lang] [HighRes_sm], 30, 12);
	else if (Temp_Config.cf_mode==MO_HOLTER) GBUFF_PutText_xy(shortm [Lang] [Holter_sm], 30, 12);
	//else if (Temp_Config.cf_mode==MO_HIGH_RES_PM) 	GBUFF_PutText_xy(shortm [Lang] [HighResPM_sm], 30, 12);
	else if (Temp_Config.cf_mode==MO_HOLTER_PM) GBUFF_PutText_xy(shortm [Lang] [Pacemaker_sm], 30, 12);
	
	//Record Duration Option
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [Duration_m], 0, 25);
	
	if (SET_Param==1) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	
	//if ((Temp_Config.cf_mode==MO_HIGH_RES)||(Temp_Config.cf_mode==MO_HIGH_RES_PM))
	if (Temp_Config.cf_mode==MO_HIGH_RES)
	{	if (Temp_Config.cf_dcode==DC_10MI) GBUFF_PutText_xy(mess [Lang] [T10m_m], 50, 25);
		else GBUFF_PutText_xy(mess [Lang] [T60m_m], 50, 25);// Dur_Code  = 4 (Dc_60MI)
	}
	else //Mode should be MO_HOLTER or MO_HOLTER_PM
	{	if (Temp_Config.cf_dcode==DC_24HR) GBUFF_PutText_xy(mess [Lang] [T24hr_m], 50, 25);
		else if (Temp_Config.cf_dcode==DC_48HR) GBUFF_PutText_xy(mess [Lang] [T48hr_m], 50, 25);
		else GBUFF_PutText_xy(mess [Lang] [T72hr_m], 50, 25);
	}
		
	//Language Option
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [Language_m], 0, 38);
	if (SET_Param==2) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	if (Temp_Config.cf_lang==PORTUGUESE)
		GBUFF_PutText_xy(mess [Lang] [Portuguese_m],60, 38);
	else if (Temp_Config.cf_lang==SPANISH)
		GBUFF_PutText_xy(mess [Lang] [Spanish_m],60, 38);
	else //Lang==0 or others
		GBUFF_PutText_xy(mess [Lang] [English_m],60, 38);
	GBUFF_SetFont(font4);
	//Print Cancel
	if (SET_Param==3) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Cancel_sm], 0, 50);
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	//Print Enter
	if (SET_Param==4) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Enter_sm], 50, 50);
	GBUFF_ActDisplay();
}

void Settings_Data_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text [Lang][Settings_m], Settings_m);
	
	//Main Body
	//Mode Option
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [Mode_m], 0, 12);
	
	if (SET_Param==0) 
	{	GBUFF_SetWriteMode(WM_SOURCE_NEG); 
		GBUFF_SetFont(font4);	
	}
	else 
	{	GBUFF_SetWriteMode(WM_SOURCE_POS); 
		GBUFF_SetFont(font3);	
	}
	
	if (Temp_Config.cf_mode==MO_HIGH_RES) GBUFF_PutText_xy(shortm [Lang] [HighRes_sm], 30, 12);
	else if (Temp_Config.cf_mode==MO_HOLTER) GBUFF_PutText_xy(shortm [Lang] [Holter_sm], 30, 12);
	//else if (Temp_Config.cf_mode==MO_HIGH_RES_PM) 	GBUFF_PutText_xy(shortm [Lang] [HighResPM_sm], 30, 12);
	else if (Temp_Config.cf_mode==MO_HOLTER_PM) GBUFF_PutText_xy(shortm [Lang] [Pacemaker_sm], 30, 12);
		
	//Record Duration Option
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [Duration_m], 0, 25);

	if (SET_Param==1) 
	{	GBUFF_SetWriteMode(WM_SOURCE_NEG); 
		GBUFF_SetFont(font4);
	}
	else 
	{	GBUFF_SetWriteMode(WM_SOURCE_POS); 
		GBUFF_SetFont(font3);
	}
		
	//if ((Temp_Config.cf_mode==MO_HIGH_RES)||(Temp_Config.cf_mode==MO_HIGH_RES_PM))
	if (Temp_Config.cf_mode==MO_HIGH_RES)
	{	if (Temp_Config.cf_dcode==DC_10MI) GBUFF_PutText_xy(mess [Lang] [T10m_m], 50, 25);
		else GBUFF_PutText_xy(mess [Lang] [T60m_m], 50, 25);// Dur_Code  = 4 (Dc_60MI)
	}
	else //Mode should be MO_HOLTER or MO_HOLTER_PM
	{	if (Temp_Config.cf_dcode==DC_24HR) GBUFF_PutText_xy(mess [Lang] [T24hr_m], 50, 25);
		else if (Temp_Config.cf_dcode==DC_48HR) GBUFF_PutText_xy(mess [Lang] [T48hr_m], 50, 25);
		else GBUFF_PutText_xy(mess [Lang] [T72hr_m], 50, 25);
	}
	
	//Language Option
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [Language_m], 0, 38);
	if (SET_Param==2) 
		{GBUFF_SetWriteMode(WM_SOURCE_NEG); 
		 GBUFF_SetFont(font4);
		}
	else 
		{GBUFF_SetWriteMode(WM_SOURCE_POS); 
		 GBUFF_SetFont(font3);
		}

	if (Temp_Config.cf_lang==PORTUGUESE)
		GBUFF_PutText_xy(mess [Lang] [Portuguese_m],60, 38);
	else if (Temp_Config.cf_lang==SPANISH)
		GBUFF_PutText_xy(mess [Lang] [Spanish_m],60, 38);
	else //Lang==0 or others
		GBUFF_PutText_xy(mess [Lang] [English_m],60, 38);
	
	GBUFF_SetFont(font4);
	//Print Cancel
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	if (SET_Param==3) 
		GBUFF_SetFont(font4);
	else 
		GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Cancel_sm], 0, 50);
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	
	//Print Enter
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	if (SET_Param==4) 
		GBUFF_SetFont(font4);
	else 
		GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Enter_sm], 50, 50);
	GBUFF_ActDisplay();
}


void Date_Time_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][Date_Time_m], Date_Time_m);
	
	//Main Body
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	GBUFF_SetFont(font3);
	//Print Actual Date
	GBUFF_PutText_xy(month_text [Lang] [Actual_Date_Time.tm_mon], 0, 12);
	char day[2];
	itoa(day, Actual_Date_Time.tm_mday);
	GBUFF_PutText_xy(day, 70, 12);
	char year[4];
	itoa(year, Actual_Date_Time.tm_year+1900);
	GBUFF_PutText_xy(year, 90, 12);
//	Print Actual Time
	char rtstr[8];
	RTime_to_Ascii(rtstr, &Actual_Date_Time);
	GBUFF_PutText_xy(rtstr, 0, 25);
//	Print Press OK to select
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess[Lang][SelectOption_m],BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [SelectOption_m], 0, 50);
	GBUFF_ActDisplay();
}

void Date_Time_Param_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][Date_Time_m], Date_Time_m);
	
	//Main Body
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	//Print Month
	if (DT_Param==0) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(month_text [Lang] [Temp_Date_Time.tm_mon], 0, 12);
	//Print Day
	if (DT_Param==1) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	char day[2];
	itoa(day, Temp_Date_Time.tm_mday);
	GBUFF_PutText_xy(day, 70, 12);
	//Print Year
	if (DT_Param==2) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	char year[4];
	itoa(year, Temp_Date_Time.tm_year+1900);
	GBUFF_PutText_xy(year, 90, 12);
	//Get Time
	char hou[2];
	RTime_to_Ho (hou, &Temp_Date_Time);
	//Print Hour
	if (DT_Param==3) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(hou, 5, 25);
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(":", 25, 25);
	char min[2], sec[2];
	RTime_to_MiSe (min, sec, &Temp_Date_Time);
	//Print Min
	if (DT_Param==4) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(min, 35, 25);
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(":", 55, 25);
	//Print Sec
	if (DT_Param==5) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(sec, 65, 25);
	//Print Cancel
	if (DT_Param==6) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Cancel_sm], 0, 38);
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	//Print Enter
	if (DT_Param==7) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Enter_sm], 50, 38);
	//Print Press OK to select
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_RIGTH);
	GBUFF_PutText_xy_2(mess[Lang][SelectOption_m],0, 50);
	//GBUFF_PutText_xy(mess [Lang] [SelectOption_m], 0, 50);
	GBUFF_ActDisplay();
}

void Date_Time_Data_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][Date_Time_m], Date_Time_m);
	
	//Main Body
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	//Print Month
	if (DT_Param==0) {GBUFF_SetWriteMode(WM_SOURCE_NEG); GBUFF_SetFont(font4);}
	else {GBUFF_SetWriteMode(WM_SOURCE_POS); GBUFF_SetFont(font3);}
	GBUFF_PutText_xy(month_text [Lang] [Temp_Date_Time.tm_mon], 0, 12);
	//Print Day
	if (DT_Param==1) {GBUFF_SetWriteMode(WM_SOURCE_NEG); GBUFF_SetFont(font4);}
	else {GBUFF_SetWriteMode(WM_SOURCE_POS); GBUFF_SetFont(font3);}
	char day[2];
	itoa(day, Temp_Date_Time.tm_mday);
	GBUFF_PutText_xy(day, 70, 12);
	//Print Year
	if (DT_Param==2) {GBUFF_SetWriteMode(WM_SOURCE_NEG); GBUFF_SetFont(font4);}
	else {GBUFF_SetWriteMode(WM_SOURCE_POS); GBUFF_SetFont(font3);}
	char year[4];
	itoa(year, Temp_Date_Time.tm_year+1900);
	GBUFF_PutText_xy(year, 90, 12);
	//Get Time
	char hou[2];
	RTime_to_Ho (hou, &Temp_Date_Time);
	//Print Hour
	if (DT_Param==3) {GBUFF_SetWriteMode(WM_SOURCE_NEG); GBUFF_SetFont(font4);}
	else {GBUFF_SetWriteMode(WM_SOURCE_POS); GBUFF_SetFont(font3);}
	GBUFF_PutText_xy(hou, 5, 25);
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(":", 25, 25);
	char min[2], sec[2];
	RTime_to_MiSe (min, sec, &Temp_Date_Time);
	//Print Min
	if (DT_Param==4) {GBUFF_SetWriteMode(WM_SOURCE_NEG); GBUFF_SetFont(font4);}
	else {GBUFF_SetWriteMode(WM_SOURCE_POS); GBUFF_SetFont(font3);}
	GBUFF_PutText_xy(min, 35, 25);
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(":", 55, 25);
	//Print Sec
	if (DT_Param==5) {GBUFF_SetWriteMode(WM_SOURCE_NEG); GBUFF_SetFont(font4);}
	else {GBUFF_SetWriteMode(WM_SOURCE_POS); GBUFF_SetFont(font3);}
	GBUFF_PutText_xy(sec, 65, 25);
	//Print Cancel
	GBUFF_SetWriteMode(WM_SOURCE_POS);
	if (DT_Param==6) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Cancel_sm], 0, 38);
	//Print Enter
	if (DT_Param==7) GBUFF_SetFont(font4);
	else GBUFF_SetFont(font3);
	GBUFF_PutText_xy(shortm [Lang] [Enter_sm], 50, 38);
	//Print Press OK to select
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess[Lang][OKtoQuit_m],BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [OKtoQuit_m], 0, 50);
	GBUFF_ActDisplay();
}

void Start_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][Start_m], Start_m);
	//Main Body
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess [Lang] [Start_Recording_m], BUFF_WITH/2, 15);
	char str[12];
	Time_to_Ascii(str, Remaining_Time);
	GBUFF_PutText_xy_2(str,BUFF_WITH/2, 38);
	GBUFF_ActDisplay();
}

void Start_Screen_PM(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][Start_m], Start_m);
	
	//Main Body
	//Channel Selection
	GBUFF_SetFont(font3); 
	GBUFF_PutText_xy(mess [Lang] [PMChDetect_a_m], 0, 12);
	GBUFF_PutText_xy(mess [Lang] [PMChDetect_b_m], 0, 25);
	GBUFF_SetFont(font4);
	char PMChannel_str[3];
	itoa(PMChannel_str,(PMChannel+1));
	GBUFF_PutText_xy(PMChannel_str,50, 25);
	
	//Register beginning 
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy(mess [Lang] [Start_Recording_m], 0, 37);
	
	//Remaining time to register beginnig
	char str[12];
	Time_to_Ascii(str, Remaining_Time);
	if (Lang == 0)
	{	GBUFF_SetTextAlign(TA_H_RIGTH);
		GBUFF_PutText_xy_2(mess [Lang] [StartRecWait_m], BUFF_WITH/4, 50);
		GBUFF_PutText_xy_2(str,BUFF_WITH/2,50);
	}
	else
	{	GBUFF_PutText_xy(mess [Lang] [StartRecWait_m], 0, 50);
		GBUFF_PutText_xy(str,70,50);
	}	
	
	GBUFF_ActDisplay();
}

void ChannelSelected_Screen(void)
{
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess [Lang] [PMChSelected_m], BUFF_WITH/2,30);
	GBUFF_ActDisplay();
	wait (50);
}

void Start2_Screen (void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][Start_m], Start_m);
	//Main Body
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [StartWait1_m], 0, 12);
	GBUFF_PutText_xy(mess [Lang] [StartWait2_m], 0, 25);
	GBUFF_ActDisplay();
}

void About_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	GBUFF_SetFont(font1);
	GBUFF_DrawHeader(text[Lang][About_m], About_m);
	//Main Body
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy(device_data [Lang] [DeviceName], 0, 12);
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(device_data [Lang] [DeviceDescription], 0, 24);
	for (unsigned char i=0; i<4; i++)
	{	Device_HWV[i]= Actual_Config.cf_HWVersion[i];
		Device_FWV[i]= Actual_Config.cf_FWVersion[i];
	}
	/*AcumCharSize_2( device_data [Lang] [Device_HW_Version],TW1,TH1);
	AcumCharSize_2( Device_HWV,TW2,TH2);
	AcumCharSize_2( device_data [Lang] [Device_FW_Version],TW3,TH3);
	AcumCharSize_2( Device_FWV,TW4,TH4);
	char DeltaX=0, LengthX = TW1+TW2+TW3+TW4;
	if (LengthX < LCD_WITH)
		DeltaX = LCD_WITH-LengthX;
	else 
		DeltaX = 0;
	Test_ScreenNum("DeltaX",DeltaX);	
	GBUFF_PutText_xy(device_data [Lang] [Device_HW_Version], 0, 37);
	GBUFF_PutText_xy(Device_HWV, TW1, 37);
	GBUFF_PutText_xy(device_data [Lang] [Device_FW_Version], TW2+DeltaX, 37);
	GBUFF_PutText_xy(Device_FWV, TW3, 37);*/
	
	GBUFF_PutText_xy(device_data [Lang] [Device_HW_Version], 0, 37);
	GBUFF_PutText_xy(Device_HWV, 61, 37);
	GBUFF_PutText_xy(device_data [Lang] [Device_FW_Version], 78, 37);
	GBUFF_PutText_xy(Device_FWV, 102, 37);
	
	GBUFF_PutText_xy("S/N: ", 0, 50);
	char SerialNumer[10]; // 9 is lenght of srial number 
	itoa(SerialNumer,Actual_Config.cf_SerialNum);
	GBUFF_PutText_xy(SerialNumer,25, 50);
	GBUFF_ActDisplay();
	/*To be considered as a reference for font===============
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy("Linea 2: gGyYjJ de texto LCD", 0, 12);
	GBUFF_SetFont(font4);
	GBUFF_PutText_xy("Linea 3: gGyYjJ de texto LCD", 0, 25);
	GBUFF_SetFont(font8);
	GBUFF_PutText_xy("Linea 4: gGyYjJ de texto LCD", 0, 38);
	//GBUFF_SetFont(font4);
	//GBUFF_PutText_xy("Linea 5: gGyYjJ de texto LCD", 0, 51);
	=========================================================*/
}

void High_Res_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	//Main Body
	GBUFF_SetFont(font4);
	if (Actual_Config.cf_mode==MO_HIGH_RES)
	{	if (Dur_Code==DC_10MI) GBUFF_PutText_xy(mess [Lang] [HighRes10m_m], 0, 0);
		else if (Dur_Code==DC_60MI) GBUFF_PutText_xy(mess [Lang] [HighRes60m_m], 0, 0);
	}
	else
	{	if (Dur_Code==DC_10MI) GBUFF_PutText_xy(mess [Lang] [HighRes10m_m], 0, 0);
		else if (Dur_Code==DC_60MI) GBUFF_PutText_xy(mess [Lang] [HighRes60m_m], 0, 0);
	}

//	Print Actual Date
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(month_text [Lang] [Actual_Date_Time.tm_mon], 0, 11);
	char day[2];
	itoa(day, Actual_Date_Time.tm_mday);
	GBUFF_PutText_xy(day, 60, 11);
	char year[4];
	itoa(year, Actual_Date_Time.tm_year+1900);
	GBUFF_PutText_xy(year, 80, 11);
//	Print Actual Time
	GBUFF_SetFont(font8);
	char rtstr[8];
	RTime_to_Ascii(rtstr, &Actual_Date_Time);
	GBUFF_PutText_xy(rtstr, 0, 23);
// Print of Remaining Time
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [TimeRemaining_m], 0, 38);
	char str[12];
	Time_to_Ascii(str, Remaining_Time);
	GBUFF_PutText_xy(str, 85, 38);
// Print Stop recording
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess [Lang] [StopRecording_m], BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [StopRecording_m], 0, 50);
	GBUFF_ActDisplay();
}
void Stop_High_Res_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
// Main Body
	GBUFF_SetFont(font4);
	if (Dur_Code==DC_10MI) GBUFF_PutText_xy(mess [Lang] [HighRes10m_m], 0, 0);
	else if (Dur_Code==DC_60MI) GBUFF_PutText_xy(mess [Lang] [HighRes60m_m], 0, 0);
// Print Actual Date
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(month_text [Lang] [Actual_Date_Time.tm_mon], 0, 11);
	char day[2];
	itoa(day, Actual_Date_Time.tm_mday);
	GBUFF_PutText_xy(day, 60, 11);
	char year[4];
	itoa(year, Actual_Date_Time.tm_year+1900);
	GBUFF_PutText_xy(year, 80, 11);
// Print Actual Time
	GBUFF_SetFont(font8);
	char rtstr[8];
	RTime_to_Ascii(rtstr, &Actual_Date_Time);
	GBUFF_PutText_xy(rtstr, 0, 23);
// Print of Remaining Time
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [TimeRemaining_m], 0, 38);
	char str[12];
	Time_to_Ascii(str, Remaining_Time);
	GBUFF_PutText_xy(str, 85, 38);
// Print of Recording Finished
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess [Lang] [RecordingFinished_m], BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [RecordingFinished_m], 0, 50);
//	if (Dur_Code==DC_10MI) GBUFF_PutText_xy(mess [Lang] [HighRes10m_m], 0, 0);
//	else if (Dur_Code==DC_60MI) GBUFF_PutText_xy(mess [Lang] [HighRes60m_m], 0, 0);
	GBUFF_ActDisplay();
}

void Up_Holter_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	//Main Body
	GBUFF_SetFont(font4);
	if (PMDetect) 
	{	if (Dur_Code==DC_24HR) GBUFF_PutText_xy(mess [Lang] [PaceMaker24hr_m], 0, 0);
		else if (Dur_Code==DC_48HR) GBUFF_PutText_xy(mess [Lang] [PaceMaker48hr_m], 0, 0);
		else if (Dur_Code==DC_72HR) GBUFF_PutText_xy(mess [Lang] [PaceMaker72hr_m], 0, 0);
	}
	else 
	{	if (Dur_Code==DC_24HR) GBUFF_PutText_xy(mess [Lang] [Holter24hr_m], 0, 0);
		else if (Dur_Code==DC_48HR) GBUFF_PutText_xy(mess [Lang] [Holter48hr_m], 0, 0);
		else if (Dur_Code==DC_72HR) GBUFF_PutText_xy(mess [Lang] [Holter72hr_m], 0, 0);
	}
	//Print Actual Date
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(month_text [Lang] [Actual_Date_Time.tm_mon], 0, 11);
	char day[2];
	itoa(day, Actual_Date_Time.tm_mday);
	GBUFF_PutText_xy(day, 60, 11);
	char year[4];
	itoa(year, Actual_Date_Time.tm_year+1900);
	GBUFF_PutText_xy(year, 80, 11);
	//Print Actual Time
	GBUFF_SetFont(font8);
	char rtstr[8];
	RTime_to_Ascii(rtstr, &Actual_Date_Time);
	GBUFF_PutText_xy(rtstr, 0, 24);
	//End of Print Actual Date & Time
	//Print of last two lines: Card removal or Remaining Time
	if (Timer_Active2)
	{
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess [Lang] [RemoveCard1_m], BUFF_WITH/2, 39);
	GBUFF_PutText_xy_2(mess [Lang] [RemoveCard2_m], BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [RemoveCard1_m], 0, 39);
	//GBUFF_PutText_xy(mess [Lang] [RemoveCard2_m], 0, 50);
	}
	else //NOT Timer_Active2
	{
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [TimeRemaining_m], 0, 39);
	char str[12];
	Time_to_Ascii(str, Remaining_Time);
	GBUFF_PutText_xy(str, 85, 39);
	if (Event_List)
		{
		GBUFF_SetFont(font3);
		GBUFF_PutText_xy(mess [Lang] [LastEventAt_m], 0, 50);
		GBUFF_SetFont(font4);
		RTime_to_Ascii(rtstr, &Event_Date_Time);
		GBUFF_PutText_xy(rtstr, 85, 50);
		//GBUFF_PutText_xy(mess [Lang] [LastEventAt_m], 0, 52);
		//GBUFF_PutText_xy("3:58:47 PM", 85, 52);
		}
	}
	GBUFF_ActDisplay();
}

void Down_Holter_Screen(void)
{
	GLCD_SetOrientation(1);
	GBUFF_ClrScr();
	//Main Body
	GBUFF_SetFont(font4);
	if (PMDetect) 
	{	if (Dur_Code==DC_24HR) GBUFF_PutText_xy(mess [Lang] [PaceMaker24hr_m], 0, 0);
		else if (Dur_Code==DC_48HR) GBUFF_PutText_xy(mess [Lang] [PaceMaker48hr_m], 0, 0);
		else if (Dur_Code==DC_72HR) GBUFF_PutText_xy(mess [Lang] [PaceMaker72hr_m], 0, 0);
	}
	else 
	{	if (Dur_Code==DC_24HR) GBUFF_PutText_xy(mess [Lang] [Holter24hr_m], 0, 0);
		else if (Dur_Code==DC_48HR) GBUFF_PutText_xy(mess [Lang] [Holter48hr_m], 0, 0);
		else if (Dur_Code==DC_72HR) GBUFF_PutText_xy(mess [Lang] [Holter72hr_m], 0, 0);
	}
	//Print Actual Date
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(month_text [Lang] [Actual_Date_Time.tm_mon], 0, 11);
	char day[2];
	itoa(day, Actual_Date_Time.tm_mday);
	GBUFF_PutText_xy(day, 60, 11);
	char year[4];
	itoa(year, Actual_Date_Time.tm_year+1900);
	GBUFF_PutText_xy(year, 80, 11);
	//Print Actual Time
	GBUFF_SetFont(font8);
	char rtstr[8];
	RTime_to_Ascii(rtstr, &Actual_Date_Time);
	GBUFF_PutText_xy(rtstr, 0, 24);
	//End of Print Actual Date & Time
	//Print of last two lines: Card removal or Remaining Time
	if (Timer_Active2)
	{
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess [Lang] [RemoveCard1_m], BUFF_WITH/2, 39);
	GBUFF_PutText_xy_2(mess [Lang] [RemoveCard2_m], BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [RemoveCard1_m], 0, 39);
	//GBUFF_PutText_xy(mess [Lang] [RemoveCard2_m], 0, 50);
	}
	else //NOT Timer_Active2
	{
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [TimeRemaining_m], 0, 39);
	char str[12];
	Time_to_Ascii(str, Remaining_Time);
	GBUFF_PutText_xy(str, 85, 39);
	if (Event_List)
		{
		GBUFF_SetFont(font3);
		GBUFF_PutText_xy(mess [Lang] [LastEventAt_m], 0, 50);
		GBUFF_SetFont(font4);
		RTime_to_Ascii(rtstr, &Event_Date_Time);
		GBUFF_PutText_xy(rtstr, 85, 50);
		//GBUFF_PutText_xy(mess [Lang] [LastEventAt_m], 0, 52);
		//GBUFF_PutText_xy("3:58:47 PM", 85, 52);
		}
	}
	GBUFF_ActDisplay();
}

void Stop_Holter_Screen(void)
{
	GLCD_SetOrientation(0);
	GBUFF_ClrScr();
	//Main Body
	GBUFF_SetFont(font4);
	if (PMDetect) 
	{	if (Actual_Config.cf_dcode==DC_24HR) GBUFF_PutText_xy(mess [Lang] [PaceMaker24hr_m], 0, 0);
		else if (Actual_Config.cf_dcode==DC_48HR) GBUFF_PutText_xy(mess [Lang] [PaceMaker48hr_m], 0, 0);
		else if (Actual_Config.cf_dcode==DC_72HR) GBUFF_PutText_xy(mess [Lang] [PaceMaker72hr_m], 0, 0);
	}
	else 
	{	if (Actual_Config.cf_dcode==DC_24HR) GBUFF_PutText_xy(mess [Lang] [Holter24hr_m], 0, 0);
		else if (Actual_Config.cf_dcode==DC_48HR) GBUFF_PutText_xy(mess [Lang] [Holter48hr_m], 0, 0);
		else if (Actual_Config.cf_dcode==DC_72HR) GBUFF_PutText_xy(mess [Lang] [Holter72hr_m], 0, 0);
	}
	//Print Actual Date
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(month_text [Lang] [Actual_Date_Time.tm_mon], 0, 11);
	char day[2];
	itoa(day, Actual_Date_Time.tm_mday);
	GBUFF_PutText_xy(day, 60, 11);
	char year[4];
	itoa(year, Actual_Date_Time.tm_year+1900);
	GBUFF_PutText_xy(year, 80, 11);
	//Print Actual Time
	GBUFF_SetFont(font8);
	char rtstr[8];
	RTime_to_Ascii(rtstr, &Actual_Date_Time);
	GBUFF_PutText_xy(rtstr, 0, 24);
	//End of Print Actual Date & Time
	//Print of Remaining Time
	GBUFF_SetFont(font3);
	GBUFF_PutText_xy(mess [Lang] [TimeRemaining_m], 0, 39);
	char str[12];
	Time_to_Ascii(str, Remaining_Time);
	GBUFF_PutText_xy(str, 85, 39);
	//Print of Recording Finished
	GBUFF_SetFont(font4);
	GBUFF_SetTextAlign(TA_H_MID);
	GBUFF_PutText_xy_2(mess [Lang] [RecordingFinished_m], BUFF_WITH/2, 50);
	//GBUFF_PutText_xy(mess [Lang] [RecordingFinished_m], 0, 50);
	GBUFF_ActDisplay();
}


void Error_Screen(void)
{
}

//El Código que sigue fue generado a título de prueba para probar las funciones de sistema
/*{	
	GBUFF_SetFont(font1);
	
	int buttons = GetPressedButtons();
	if(buttons & BT_RIGHT){
		Beep(3000, 25);
		GBUFF_ClrScr();
		//uint8_t rbuf[512];
		//int count;
		GBUFF_PutText_xy("Iniciando efs_init", 20, 20);GBUFF_ActDisplay();
		if(efs_init(&efs, 0) != 0) 
			GBUFF_PutText_xy("Error en efs_init", 20, 30);
		else {
			GBUFF_PutText_xy("OK efs_init", 20, 30);GBUFF_ActDisplay();
			if(file_fopen(&file, &efs.myFs, "output.txt", 'w') != 0) GBUFF_PutText_xy("Error en file_fopen", 20, 40);
			else {
				GBUFF_PutText_xy("Ok file_fopen", 20, 40);GBUFF_ActDisplay();
				char line[] = "Prueba de escritura a la SD desde el Holter\n\nUltima Linea";
				if(file_write(&file, strlen(line), line) <= 0) GBUFF_PutText_xy("Error en file_write", 20, 50);
				else GBUFF_PutText_xy("ok file_write", 20, 50);
				file_fclose(&file);
				fs_flushFs( &(efs.myFs) );
				
				//if((count = file_read(&file, 512, rbuf)) <= 0) GBUFF_PutText_xy("Error en file_read", 20, 50);
				//else {
				//	rbuf[count] = 0;
				//	GBUFF_PutText_xy(rbuf, 20, 50);
				//}
			}
			fs_umount( &efs.myFs );
		}
	}
	if(buttons & BT_LEFT){
	Beep(2000, 25);
		//GBUFF_ClrScr();
		//GBUFF_PutWin32Bmp(image1, 0, 0);
		RTC_SetSeconds((uint32_t)0xFFFFFFFF - 10);
	}
	if(buttons & BT_OK){
		GBUFF_ClrScr();
		//GBUFF_PutText_xy("Hola Mundo!!!", 20, 30);
		uint32_t secs;
		char msg[32];
		RTC_GetSeconds(&secs);
		itoa(msg, secs);
		GBUFF_PutText_xy(msg, 20, 30);
		Beep(2000, 25);
	}
	
	GBUFF_ActDisplay();

	return 0;
}*/

