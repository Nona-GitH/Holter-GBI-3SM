#include <inttypes.h>
#include <string.h>
#include "efs.h"

#include "AT91SAM7S256.h"
#define __inline extern inline
#include "lib_AT91SAM7S64.h"

#include "drv_NT75xx.h"
#include "gbuff.h"

#define RAMFUNC __attribute__ ((long_call, section (".fastrun")))

#define MCK_FREQ_KHZ 9216

//=======================================================================
//=====  REMOVAL OF CONSTANTS ASSOCIATED TO THE APPLICATION MODULE ======
//=======================================================================
//const uint8_t image1[] = 
//#include "test.c"
//const uint8_t font1[] = 
//#include "MSSansSerif8.c"
//=====End of REMOVAL Associated to the Application Module================
//========================================================================


EmbeddedFileSystem efs;
EmbeddedFile file;

#define SD_POW AT91C_PIO_PA10


//-------------------------------------------------------------------------
//General
__inline void AT91F_PIO_EnablePullup(
	AT91PS_PIO pPio,             // \arg pointer to a PIO controller
	unsigned int pullupEnable)   // \arg enable pullup on PIO
{
		// Connect or not Pullup
	pPio->PIO_PPUER = pullupEnable;
}

__inline void AT91F_PIO_DisablePullup(
	AT91PS_PIO pPio,             // \arg pointer to a PIO controller
	unsigned int pullupDisable)   // \arg enable pullup on PIO
{
		// Connect or not Pullup
	pPio->PIO_PPUDR = pullupDisable;
}
//=======================================================================
//=====  TICK TIMER INTERRUPT WITH APPLICATION MODULE CODE ==============
//=======================================================================
//-------------------------------------------------------------------------
//system Tick
volatile uint8_t go_on;
volatile uint32_t tick;

RAMFUNC void Pit_irq_handler(void)
{
	AT91F_PITGetPIVR(AT91C_BASE_PITC);//clear interrupt by reading
	go_on = 1;
	tick++;
	//=====  CODE ASSOCIATED TO THE APPLICATION MODULE  ================
	//NL 2007-03-28: The following functions are called from the Tick Timer Interrupt routine
	//to avoid count error. These functions are defined below => Compiler will report
	//"Implicit Declaration"
	Get_Remaining_Time();
	Check_Timers();
	
	//IMPORTANT: if after pressing the button the effect is too delayed, consider to place
	//the ReadButtons function here
	ReadButtons();
	PollBuzzer();
}
//=======================================================================
//-------------------------------------------------------------------------
//Buttons //add rate programable
#define BT_LEFT		(1<<1)
#define BT_RIGHT	(1<<2)
#define BT_OK		(1<<5)
#define BT_ALL_BT (BT_LEFT | BT_RIGHT | BT_OK)
#define BT_BOUNCE_TOUT	5

//=======================================================================
//=====  CODE ASSOCIATED TO THE APPLICATION MODULE  =====================
//=======================================================================
//INCLUDE, VARIABLES, CONSTANTS AND FUNCTIONS
//Include Files . . . . . . . . . . . . . . . . . . . . . . . . . . . . .
#include <maindecl.h>
//External Variables for Application Module . . . . . . . . . . . . . . .
extern unsigned char Timer_Active, Timer_Active2, Timer_StartRecord;
extern unsigned char Record_Ended, New_Second, Update_FAT,Study_Finished;
extern int State, Buttons, Low_Bat;
extern uint32_t Wait_End, Wait_End2, Wait_End3, Wait_StartRecord;
extern uint32_t Remaining_Time, Next_tick_Check, scnds; //NL_Timer;
extern uint32_t ArrayOfEvent[128], PM_Event;
extern unsigned char ECGStored;// boolean variable to decide if the study was processed or not
extern unsigned char PMDetect, PMChannel;

// Functions created to support the Application Module  . . . . . . . . . 
//*----------------------------------------------------------------------
//* Function Name       : wait
//* Object              : Software waiting loop
//* Input Parameters      : Waiting time in tens of milliseconds
//* Output Parameters   : none
//-----------------------------------------------------------------------
void wait ( int time )
{
	uint32_t endwait;
	endwait= tick + time;
	while (tick <= endwait) {};
}
//*-----------------------------------------------------------------------
//* Function Name       : Check_Timers
//* Object              : Check programmed delay and generate TimeOut
//*						  This function wll be called from the Tick Timer Interrupt
//* Input Parameters    : none. It uses global variables int Delay, and unsigned char Timer_Active
//* Output Parameters   : none. It uses global variables
//*-----------------------------------------------------------------------
unsigned char PinSet=1;

RAMFUNC void Check_Timers (void)
{	
	if (Timer_Active && (tick > Wait_End)) Timer_Active= 0;
	if (Timer_Active2 && (tick > Wait_End2)) Timer_Active2= 0;
	if (Timer_StartRecord && (tick > Wait_StartRecord)) START_RECORDING(); 
	
	//Generate a 1Hz square signal in pin TEST of microcontroller
	if (PinSet && (tick > Wait_End3))  
	{	TEST_PIN_Set();
		PinSet=0; 
		Start_Delay3(50); // 500ms
	} 
	else if ((!PinSet) && (tick > Wait_End3))  
	{	TEST_PIN_Clear();
		PinSet=1; 
		Start_Delay3(50); // 500ms
	}
}
//---------------------------------------------------------------------------------------
//  Function Name       : Get_Remaining_Time
//  Object              : Updates Down_Counter of Record Duration, expressed in seconds.
// 						  Synchronize Record Duration with Timer Ticks
//						  Record_Ended=1 stops the CountDown
//  Input Parameters    : none. Only global variables
//  Output Parameters   : none. Only global variables modified.
//---------------------------------------------------------------------------------------
RAMFUNC void Get_Remaining_Time (void)
{	
	if ((!Record_Ended) && (tick>=Next_tick_Check))// && (!Timer_StartRecord))
	{	Next_tick_Check +=100;
		Remaining_Time--;
		scnds++; 
		//NL_Timer++; //temporary instruction for testing
		New_Second=1;
		if (Remaining_Time==0) Record_Ended=1;
		//Flag to Update Fat generated every 30 minutes
		else if ((Remaining_Time % 1800)==0) Update_FAT=1; 
	}
}
//=====End of Code Associated to the Application Module===================
//========================================================================

int pressedButtons;

RAMFUNC void ReadButtons(void)
{
	static int lastState = 0, bounceTimer = 0;
	int actState = ~AT91F_PIO_GetInput(AT91C_BASE_PIOA) & BT_ALL_BT;
	if(actState == 0 || actState != lastState)
	{	bounceTimer = BT_BOUNCE_TOUT;
		lastState = actState;
	}else if(bounceTimer != 0 && --bounceTimer == 0) pressedButtons = actState;
}

RAMFUNC int GetPressedButtons(void)
{
	int aux = pressedButtons;
	pressedButtons = 0;
	return aux;
}
//-------------------------------------------------------------------------
//POWER FAIL
//Por ahora poleado para ser atendido por la aplicacion
//se puede hacer por interrupcion, analizar necesidad

#define POW_FAIL_PIN AT91C_PIO_PA19

RAMFUNC int ReadPowFailStatus(void) //retorna != 0 si esta en power fail, cero si esta power ok
{
	return ~AT91F_PIO_GetInput(AT91C_BASE_PIOA) & POW_FAIL_PIN;
}
//-------------------------------------------------------------------------
//TEST PIN

#define TEST_PIN AT91C_PIO_PA8

void TEST_PIN_Set(void)
{
	AT91F_PIO_SetOutput(AT91C_BASE_PIOA, TEST_PIN);
}

void TEST_PIN_Clear(void)
{
	AT91F_PIO_ClearOutput(AT91C_BASE_PIOA, TEST_PIN);
}

//-------------------------------------------------------------------------
//ADC Interno
//Lectura de tensiones de diagnostico

#define ADC_CH_VBAT		4
#define ADC_CH_VCCIO	5
#define ADC_CH_VCORE	6
#define ADC_CH_VREF		7

#define CH_VBAT_SACLE	1
#define CH_VCCIO_SACLE	2
#define CH_VCORE_SACLE	1
#define CH_VREF_SACLE	1

#define CH_VBAT_NOM		1500
#define CH_VCCIO_NOM	3300
#define CH_VCORE_NOM	1800
#define CH_VREF_NOM		2500

#define CH_VBAT_MIN		1400
#define CH_VCCIO_MIN	3200/2 // entra al uC desde un divisor resistivo 
#define CH_VCORE_MIN	1700
#define CH_VREF_MIN		2450

#define CH_VBAT_MAX		1600
#define CH_VCCIO_MAX	3400/2 // entra al uC desde un divisor resistivo  
#define CH_VCORE_MAX	1900
#define CH_VREF_MAX		2550

#define ADC_PRESCAL		0
#define ADC_STARTUP		11
#define ADC_SHTIM		8

uint32_t ReadVoltage(uint8_t adc_ch)//retorna el valor en mV, tarda 25us aprox
{
	AT91PS_ADC pAdc = AT91C_BASE_ADC;// pointer to ADC controller = (ADC) Base Address
	
	pAdc->ADC_CHDR = 0xFFFFFFFF; 	// ADC Channel Disable Register
	pAdc->ADC_CHER = 1 << adc_ch;	// ADC Channel Enable Register
	pAdc->ADC_CR = AT91C_ADC_START;	// ADC Control Register = Start Conversion
	while((pAdc->ADC_SR & AT91C_ADC_DRDY) == 0);	// ADC Status Register & ADC Data Ready
	return (pAdc->ADC_LCDR * 3000 + 512) / 1024;	// ADC Last Converted Data Register
}

uint32_t VBAT_value, VCCIO_value, VCORE_value, VREF_value;
unsigned char VBAT_status=0, VCCIO_status=0, VCORE_status=0, VREF_status=0;

char  Check_LevelVoltage(void)
{	
	VBAT_value = ReadVoltage(ADC_CH_VBAT);
	if ((VBAT_value >= CH_VBAT_MIN) && (VBAT_value <= CH_VBAT_MAX)) VBAT_status = 1;
	else VBAT_status = 0;
	
	VCCIO_value = ReadVoltage(ADC_CH_VCCIO);
	if ((VCCIO_value >= CH_VCCIO_MIN) && (VCCIO_value <= CH_VCCIO_MAX)) VCCIO_status = 1;
	else VCCIO_status = 0;
	
	VCORE_value = ReadVoltage(ADC_CH_VCORE);
	if ((VCORE_value >= CH_VCORE_MIN) && (VCORE_value <= CH_VCORE_MAX)) VCORE_status = 1;
	else VCORE_status = 0;
	
	VREF_value = ReadVoltage(ADC_CH_VREF);
	if ((VREF_value >= CH_VREF_MIN) && (VREF_value <= CH_VREF_MAX)) VREF_status = 1;
	else VREF_status = 0;
	
	CheckLevelVoltaje_Screen(VBAT_value,VCCIO_value,VCORE_value,VREF_value);
	
	return 1;
}

//-------------------------------------------------------------------------
//Buzzer //add music by table with pauses

#define BUZZER_IO AT91C_PA0_TIOA0

uint32_t endBuzzer;

void Beep(uint16_t freq, uint8_t time)
{
	AT91F_PIO_CfgPeriph( AT91C_BASE_PIOA, 0, BUZZER_IO);
	AT91F_PMC_EnablePeriphClock(AT91C_BASE_PMC, 1 << AT91C_ID_TC0);
	AT91PS_TC ptr = AT91C_BASE_TC0;
	ptr->TC_CMR = AT91C_TC_WAVE | AT91C_TC_CLKS_TIMER_DIV4_CLOCK | AT91C_TC_WAVESEL_UP_AUTO | AT91C_TC_ACPA_SET |
					AT91C_TC_ACPC_CLEAR;
	unsigned int per = (((MCK_FREQ_KHZ * 1000) / 128) + freq / 2) / freq;
	ptr->TC_RC = per;
	ptr->TC_RA = (per + 1) / 2;
	ptr->TC_CCR = AT91C_TC_CLKEN | AT91C_TC_SWTRG;
	endBuzzer = tick + time;
}

RAMFUNC void PollBuzzer(void)
{
	if(tick >= endBuzzer){
		AT91PS_TC ptr = AT91C_BASE_TC0;
		ptr->TC_CCR = AT91C_TC_CLKDIS;
		AT91F_PMC_DisablePeriphClock(AT91C_BASE_PMC, 1 << AT91C_ID_TC0);
		AT91F_PIO_CfgOutput(AT91C_BASE_PIOA, BUZZER_IO);
		AT91F_PIO_SetOutput(AT91C_BASE_PIOA, BUZZER_IO);
	}
}

void StopBuzzer(void)
{
	endBuzzer = tick;
	PollBuzzer();
}
//-------------------------------------------------------------------------
//Flash programming
#define FLASH_PAGE_SIZE 256
#define FLASH_START 0x00100000
#define FLASH_SIZE	(256*1024)
#define FLASH_END	(FLASH_START+FLASH_SIZE-1)

#define enable_interrupt() {AT91C_BASE_AIC->AIC_DCR &= ~AT91C_AIC_DCR_GMSK;}
#define disable_interrupt() {AT91C_BASE_AIC->AIC_DCR |= AT91C_AIC_DCR_GMSK;}

RAMFUNC int FLASH_UnlockPage(void * dest)
{
	uint16_t page_num;
	AT91PS_MC ptr = AT91C_BASE_MC;
	uint32_t status;
	
	disable_interrupt();
	while((ptr->MC_FSR & AT91C_MC_FRDY) == 0);
	page_num = (((uint32_t)dest) - FLASH_START) / FLASH_PAGE_SIZE;
	ptr->MC_FMR = (10 <<16);//Ciclos en 1 usec = 10, 0 wait cycles.
	ptr->MC_FCR = AT91C_MC_FCMD_UNLOCK | (page_num << 8) | (0x5A000000);
	while(((status = ptr->MC_FSR) & AT91C_MC_FRDY) == 0);
	enable_interrupt();
	if((status & (AT91C_MC_LOCKE | AT91C_MC_PROGE)) != 0) return -1;
	return 0;
}

RAMFUNC int FLASH_WritePage(void * dest)
{
	uint16_t page_num;
	AT91PS_MC ptr = AT91C_BASE_MC;
	uint32_t status;
	
	disable_interrupt();
	page_num = (((uint32_t)dest) - FLASH_START) / FLASH_PAGE_SIZE;
	ptr->MC_FMR = (14 <<16);//Ciclos en 1.5usec = 14, 0 wait cycles.
	ptr->MC_FCR = AT91C_MC_FCMD_START_PROG | (page_num << 8) | (0x5A000000);
	while(((status = ptr->MC_FSR) & AT91C_MC_FRDY) == 0);
	enable_interrupt();
	if((status & (AT91C_MC_LOCKE | AT91C_MC_PROGE)) != 0) return -1;
	return 0;
}

RAMFUNC int FLASH_WriteBuff(void * dest, void * src, int len)
{
	uint32_t buff[FLASH_PAGE_SIZE/4];
	uint32_t * buff_ptr;
	uint32_t * page_ini;
	uint16_t page_idx;
	uint16_t page_cp_len;
	
	
	while(1){
		if(((uint32_t)dest + len - 1) > FLASH_END || ((uint32_t)dest) < FLASH_START) return -1;
		page_ini = (uint32_t*)(((uint32_t)dest) & ~((uint32_t)FLASH_PAGE_SIZE - 1));
		memcpy(buff, page_ini, FLASH_PAGE_SIZE);
		page_idx = (uint8_t*)dest - (uint8_t*)page_ini;
		if((page_cp_len = FLASH_PAGE_SIZE - page_idx) > len) page_cp_len = len;
		memcpy(((uint8_t*)buff) + page_idx, src, page_cp_len);
		buff_ptr = buff;
		
		if(FLASH_UnlockPage(dest) < 0) return -1;
		for(page_idx = FLASH_PAGE_SIZE / 4; page_idx > 0; page_idx--)
			*page_ini++ = *buff_ptr++;
		if(FLASH_WritePage(dest) < 0) return -1;
		
		if((len -= page_cp_len) == 0) return 0;
		dest = (char*)dest + page_cp_len;
		src = (char*)src + page_cp_len;
	}
}

//-------------------------------------------------------------------------
// Real Time Clock
#define RTC_SLAVE_ADD 0x68
#define RTC_CNTR_OFF 0
//seconds counter
#define RTC_CTRL_OFF 4
//value = 0x80
#define RTC_TRICKLE_OFF 5
//value = 0
#define TWI_FREQ_KHZ 100
#define RTC_POW	AT91C_PIO_PA7

void RTC_PowOn(void)//El RTC para inicializarse puede tardar hasta 250ms
{
	AT91F_PIO_CfgPeriph( AT91C_BASE_PIOA, AT91C_PA3_TWD | AT91C_PA4_TWCK, 0);
	AT91F_PIO_CfgOpendrain( AT91C_BASE_PIOA, AT91C_PA3_TWD | AT91C_PA4_TWCK);
	AT91F_PIO_EnablePullup( AT91C_BASE_PIOA, AT91C_PA3_TWD | AT91C_PA4_TWCK);
	AT91F_PMC_EnablePeriphClock(AT91C_BASE_PMC, 1 << AT91C_ID_TWI);
	AT91F_PIO_CfgOutput(AT91C_BASE_PIOA, RTC_POW);
	AT91F_PIO_SetOutput(AT91C_BASE_PIOA, RTC_POW); 
}

void RTC_PowOff(void)
{
	AT91F_PIO_CfgOutput(AT91C_BASE_PIOA, RTC_POW);
	AT91F_PIO_ClearOutput(AT91C_BASE_PIOA, RTC_POW);
	AT91F_PIO_CfgOutput( AT91C_BASE_PIOA, AT91C_PA3_TWD | AT91C_PA4_TWCK);
	AT91F_PIO_ClearOutput(AT91C_BASE_PIOA, AT91C_PA3_TWD | AT91C_PA4_TWCK);
	AT91F_PIO_CfgOpendrain( AT91C_BASE_PIOA, 0);
	AT91F_PIO_DisablePullup( AT91C_BASE_PIOA, AT91C_PA3_TWD | AT91C_PA4_TWCK);
	AT91F_PMC_DisablePeriphClock(AT91C_BASE_PMC, 1 << AT91C_ID_TWI);
}


int RTC_SetSeconds(uint32_t sec)
{
	uint8_t *ptr = (uint8_t *)&sec;
	uint32_t status;
	
	StopBuzzer(); //Parche para evitar el cuelgue en operacion del RTC junto con el Buzzer
	AT91PS_TWI pTwi = AT91C_BASE_TWI;
	pTwi->TWI_CWGR = ((MCK_FREQ_KHZ/(TWI_FREQ_KHZ*2)-3+1) << 0) | ((MCK_FREQ_KHZ/(TWI_FREQ_KHZ*2)-3+1) << 8);
	pTwi->TWI_CR = AT91C_TWI_MSEN;
	pTwi->TWI_MMR = (RTC_SLAVE_ADD << 16) | AT91C_TWI_IADRSZ_1_BYTE;
	pTwi->TWI_IADR = 0;
	for(int i = 0; i < (sizeof(sec) + 2); i++){
		if(i < 4) pTwi->TWI_THR = *ptr++;
		else pTwi->TWI_THR = 0;
		if(i == 0) pTwi->TWI_CR = AT91C_TWI_START;
		while(((status = pTwi->TWI_SR) & AT91C_TWI_TXRDY) == 0);
		if((status & AT91C_TWI_NACK) != 0) return -1;
	}
	pTwi->TWI_CR = AT91C_TWI_STOP;
	while(((status = pTwi->TWI_SR) & AT91C_TWI_TXCOMP) == 0);
	if((status & AT91C_TWI_NACK) != 0) return -1;
	return 0;
}

int RTC_GetSeconds(uint32_t * sec)
{
	uint8_t *ptr = (uint8_t *)sec;
	
	StopBuzzer(); //Parche para evitar el cuelgue en operacion del RTC junto con el Buzzer
	AT91PS_TWI pTwi = AT91C_BASE_TWI; // pointer to a TWI controller = (TWI) Base Address
	
	// TWI_CWGR = Clock Waveform Generator Register
	pTwi->TWI_CWGR = ((MCK_FREQ_KHZ/(TWI_FREQ_KHZ*2)-3+1) << 0) | ((MCK_FREQ_KHZ/(TWI_FREQ_KHZ*2)-3+1) << 8);
	
	pTwi->TWI_CR = AT91C_TWI_MSEN; // TWI Control Register = TWI Master Transfer Enabled
	pTwi->TWI_MMR = (RTC_SLAVE_ADD << 16); // TWI Master Mode Register = address of RTC slave 
	pTwi->TWI_THR = 0; // Transmit Holding Register
	
	pTwi->TWI_CR = AT91C_TWI_START | AT91C_TWI_STOP; // TWI Control Register = Send a START or STOP Condition
	
		// Status Register  //TWI Transmission Completed
	while((pTwi->TWI_SR & AT91C_TWI_TXCOMP) == 0);  
	
					//Overrun Error //Underrun Error //Not Acknowledged
	if((pTwi->TWI_SR & (AT91C_TWI_OVRE | AT91C_TWI_UNRE | AT91C_TWI_NACK)) != 0) return -1;
	
										   // TWI Master Read Direction
	pTwi->TWI_MMR = (RTC_SLAVE_ADD << 16) | AT91C_TWI_MREAD;
	pTwi->TWI_THR = 0;
	pTwi->TWI_CR = AT91C_TWI_START;
	
	for(int i = 0; i < (sizeof(*sec) + 1); i++)
	{						  //TWI Receive holding register ReaDY
		while((pTwi->TWI_SR & AT91C_TWI_RXRDY) == 0);
		
							//Overrun Error //Underrun Error //Not Acknowledged
		if((pTwi->TWI_SR & (AT91C_TWI_OVRE | AT91C_TWI_UNRE | AT91C_TWI_NACK)) != 0)
		{
			pTwi->TWI_CR = AT91C_TWI_STOP;
			
			while((pTwi->TWI_SR & AT91C_TWI_TXCOMP) == 0);
			return -1;
		}
							// Receive Holding Register
		if(i > 0) *ptr++ = pTwi->TWI_RHR;
		else *ptr = pTwi->TWI_RHR;
	}
	
	pTwi->TWI_CR = AT91C_TWI_STOP;
	
	while((pTwi->TWI_SR & AT91C_TWI_TXCOMP) == 0);
	
	if((pTwi->TWI_SR & (AT91C_TWI_OVRE | AT91C_TWI_UNRE | AT91C_TWI_NACK)) != 0) return -1;
	
	return 0;
}
//===== ADQUISITION FUNCTIONS ================================================================
#define SSC_CLK_FREQ_KHZ 20000
#define SAMPLE_BUFF_DEEP 64
#define CHAN_COUNT 3
#define SAMPLE_BUFF_COUNT (SAMPLE_BUFF_DEEP*CHAN_COUNT) //=192
#define RX_BUFF_COUNT 11

int16_t rxBuff[RX_BUFF_COUNT][SAMPLE_BUFF_COUNT];
uint16_t txBuff[SAMPLE_BUFF_COUNT];
uint8_t lastBuffIdx, firstBuffIdx;

#define ADC_CONF_SLP 	(1<<1)
#define ADC_CONF_UNI 	(1<<2)
#define ADC_CONF_COM 	(1<<3)
#define ADC_CONF_S0 	(1<<4)
#define ADC_CONF_S1 	(1<<5)
#define ADC_CONF_OS 	(1<<6)
#define ADC_CONF_SD 	(1<<7)

#define ADC_CONF_BASE 	(ADC_CONF_COM | ADC_CONF_SD)
#define ADC_SEL_CH0		0
#define ADC_SEL_CH1		ADC_CONF_OS
#define ADC_SEL_CH2		ADC_CONF_S0

#define AD_CONV_PIN 	AT91C_PA15_TIOA1  

int16_t graphSample[CHAN_COUNT];

#define MAX_DECIM_LEN 511

const int16_t decimFilter1000[] = {
#include "coefdecim1000.dat"
};
const int16_t decimFilter256[]  = {
#include "coefdecim256.dat"
};

int16_t decimCoef[MAX_DECIM_LEN];
uint16_t decimLen;
uint8_t decimRed;

#define REC_BUFF_LEN (512*3*10) //15360 bytes: 20sec@256sps,1byte ; 10sec@256sps,2byte ; 2.56sec@1000sps,2byte
int16_t recBuffers[2][REC_BUFF_LEN/2];
int8_t * recFillPtr8 = (int8_t*)recBuffers[0];
int16_t * recFillPtr16 = recBuffers[0];
uint8_t recBuffId = 0;
int recFillLeft = REC_BUFF_LEN;
uint8_t * recReadyBuff = NULL;
uint8_t recDataSize;

uint8_t acqing, rxing, txing;
char acq_mode;

RAMFUNC uint8_t * GetRecBuff(void)
{
	uint8_t * aux = recReadyBuff;
	recReadyBuff = NULL;
	return aux;
}

#define Umbral 1500 //= 1mV

/* 
El algoritmo escrito aqui permite analizar si hay pulso de marcapasos utilizando un filtro derivativo de orden 2: 
				Y(n) = X(n) - X(2n); 
Y es salida filtrada
X es la señal de entrada (señal adquirida a 12KHz)  
n es el numero de muestra 

El analisis se hace sobre un solo canal y sobre señales adquiridas a 12KHz con el grbador GBI-3SM. En este caso se puede
seleccionar el canal sobre el cual se va a realizar la deteccion de marcapasos, para ello es necesario cambiar el valor 
de la  variables PMChannel. 

	PMChannel = 0 => PacemakerDetect trabaja sobre canal 1
  
	PMChannel = 1 => PacemakerDetect trabaja sobre canal 2

	PMChannel = 2 => PacemakerDetect trabaja sobre canal 3

Se considera que hay pulso de marcapaso cdo la señal bifasica del filtro (Yn) es mayor a +- Umbral dentro de una ventana
temporal de 24 muestras (equivale a aprox 2ms = tw).
En este algoritmo se contempla el caso de que la señal bifasica del filtro (correspondiente al pulso de estimulacion) 
comience con lobulo positivo ó con lobulo negativo. Si detectado un umbral positivo dentro de los 2 ms siguientes se 
encuentra umbral negativo, entonces hay pulso de marcapasos y se almacena el numero de muestra a 12KHz, contado desde el 
cominzo de la adquisicion (Sample+ChaSample). Este numero de muestra divido 12 representa los seg corridos desde el comienzo
de la grabacion, de esta forma se correlaciona el pulso de marcapasos con el de la señal de ECG almacenada en el archivo
ECG3SM.DAT que genera el grabador. Se sigue el mismo análisis si se comienza detectando un umbral negativo.
El Umbral esta fijado en +- 1500hex (aprox +- 1.5mV), este nivel sale de la experiencia practica, uno mas bajo permite que 
el todo el ruido ambiente (electrodos al aire) sea interpretado como pulso de marcapasos y uno mas alto puede ocacoinar la 
falla de deteccion de pulso de marcapaso valido.
El algoritomo contempla el caso en que la deteccion del primer umbral (neg o pos) este dentro de las ultimas 23 muestras del
buffer de señal que se esta analizando en ese momento (192 muestras = 64 muestras * 3 canales). En este caso, para determinar 
si hay pulso de marcapaso es necesario utilizar los datos del siguiente buffer pero continuando en el analisis dentro de la 
ventana temporal de 2ms (tw). Esto se codifica mediante las variables Pos_SpikeDetected y Neg_SpikeDetected,

  Pos_SpikeDetected: indica deteccion previa por pico positivo; analisis interrumpido por deteccion dentro de las ultimas
					 23 muestras, el mismo debe continuar buscando un pico menor a Umbral con los tw valores restantes en 
					 el siguiente buffer.

  Neg_SpikeDetected: indica deteccion previa por pico negativo; analisis interrumpido por deteccion dentro de las ultimas
					 23 muestras, el mismo debe continuar buscando un pico mayor a Umbral con los tw valores restantes en 
					 el siguiente buffer.
Toda ves que se detecta un pulso, previo a abandonar la funcion PacemakerDetect (return), se calculan los valores iniciales
para el calculo de Yn en el siguiente buffer (Xn_ant y Xn_2ant) y el numeor de muestras totales que hata el momento se ha 
analizado.
*/

RAMFUNC int PacemakerDetect(int16_t *signal)
{
	static int Sample=0;
	static short Xn_ant =0, Xn_2ant=0;
	static char tw=24;
	static char Pos_SpikeDetected=0, Neg_SpikeDetected=0;
	char ChaSample=0, Count=SAMPLE_BUFF_DEEP; 
	short Yn, *pSig;

	pSig = signal;
	
	while(Count--)
	{	ChaSample = SAMPLE_BUFF_DEEP - Count;
		Yn = *pSig - Xn_2ant; // derivativo n=2
		if (PM_Event<128)
		{
			if ( ((Yn>=Umbral) || Pos_SpikeDetected) && (!Neg_SpikeDetected) )//deteccion por pico positivo
			{	while ((Count)&&(tw))
				{	ChaSample = SAMPLE_BUFF_DEEP - Count; 
					Xn_2ant= Xn_ant; 
					Xn_ant = *pSig;  
					pSig += CHAN_COUNT;
					Yn = *pSig - Xn_2ant; // derivativo n=2
					if (Yn<=(-Umbral))
					{	ArrayOfEvent[PM_Event++]=Sample+ChaSample;//numero de muestra a 12KHz de grabacion desde inicio grabacion 
						Sample += SAMPLE_BUFF_DEEP;
						Pos_SpikeDetected=0;
						Xn_2ant = *(signal + ((SAMPLE_BUFF_DEEP-2)*CHAN_COUNT));
						Xn_ant  = *(signal + ((SAMPLE_BUFF_DEEP-1)*CHAN_COUNT));
						tw = 24;
						return;
					}
					Count--;
					tw--;
				}
				if (tw > Count) // salgo x deteccion pico en ultimas 23 muestras,necesito el siguiente buffer para definir 
				{	Pos_SpikeDetected=1;
					Sample += SAMPLE_BUFF_DEEP;
					Xn_2ant = *(signal + ((SAMPLE_BUFF_DEEP-2)*CHAN_COUNT));
					Xn_ant  = *(signal + ((SAMPLE_BUFF_DEEP-1)*CHAN_COUNT));
					return;
				}
				tw = 24;
				Pos_SpikeDetected=0;
			}			
			
			if ( ((Yn<=(-Umbral))  || Neg_SpikeDetected) && (!Pos_SpikeDetected) )//deteccion por pico negativo
			{	while ((Count)&&(tw))
				{	ChaSample = SAMPLE_BUFF_DEEP - Count;
					Xn_2ant= Xn_ant; 
					Xn_ant = *pSig;  
					pSig += CHAN_COUNT;
					Yn = *pSig - Xn_2ant; // derivativo n=2
					if (Yn>=Umbral)	
					{	ArrayOfEvent[PM_Event++]=Sample+ChaSample;//numero de muestra a 12KHz de grabacion desde inicio grabacion 
						Sample += SAMPLE_BUFF_DEEP;
						Xn_2ant = *(signal + ((SAMPLE_BUFF_DEEP-2)*CHAN_COUNT));
						Xn_ant  = *(signal + ((SAMPLE_BUFF_DEEP-1)*CHAN_COUNT));
						Neg_SpikeDetected=0;
						tw = 24;
						return;
					}
					Count--;
					tw--;
				}
				if (tw > Count) // salgo x deteccion pico en ultimas 23 muestras,necesito el siguiente buffer para definir 
				{	Neg_SpikeDetected=1;
					Sample += SAMPLE_BUFF_DEEP;
					Xn_2ant = *(signal + ((SAMPLE_BUFF_DEEP-2)*CHAN_COUNT));
					Xn_ant  = *(signal + ((SAMPLE_BUFF_DEEP-1)*CHAN_COUNT));
					return;
				}
				tw = 24;
				Neg_SpikeDetected = 0;
			}
		}
		Xn_2ant= Xn_ant;
		Xn_ant = *pSig;
		pSig += CHAN_COUNT;
	}
	Sample += SAMPLE_BUFF_DEEP;
}

RAMFUNC int Convolute(int16_t * signal, int16_t * filter, uint16_t count)
{	
	int acc = 0;
	
	while(count--){
		acc += *signal * *filter++;
		signal += CHAN_COUNT;
	}
	return acc;
}

RAMFUNC void ProcessNewFastSampleBuffer(int16_t * buffA, uint16_t lenA, int16_t * buffB)
{
	static uint8_t iniOff = 0;
	int16_t *ptrA, *ptrCoef;
	uint16_t countA, countB;
	uint8_t ch;
	int chVal;
	
	if (PMDetect) PacemakerDetect(buffA);
	
	do{
		AT91PS_PDC pPDC = AT91C_BASE_PDC_SSC;
		if(pPDC->PDC_TNCR == 0)
		{	pPDC->PDC_TNPR = (uint32_t)txBuff;
			pPDC->PDC_TNCR = SAMPLE_BUFF_COUNT;
		}
		
		ptrA = buffA + iniOff * CHAN_COUNT;
		if((countA = lenA - iniOff) > decimLen) countA = decimLen;
		countB = decimLen - countA;
		ptrCoef = decimCoef + countA;
		for(ch = 0; ch < CHAN_COUNT; ch++)
		{	graphSample[ch] = *ptrA;
			chVal = (Convolute(ptrA++, decimCoef, countA) + Convolute(buffB + ch, ptrCoef, countB));
			chVal /= 65536;
			switch(recDataSize)
			{	case 1:
					chVal = chVal / 40;
					if(chVal > 127) chVal = 127;
					if(chVal < -128) chVal = -128;
					*recFillPtr8++ = chVal;
					recFillLeft -= 1;
					break;
				case 2:
					*recFillPtr16++ = chVal;
					recFillLeft -= 2;
					break;
			}
		}
		if(recFillLeft == 0)
		{	recReadyBuff = (uint8_t *)recBuffers[recBuffId];
			if(++recBuffId >= 2) recBuffId = 0;
			recFillPtr16 = recBuffers[recBuffId];
			recFillPtr8 = (int8_t*)recFillPtr16;
			recFillLeft = REC_BUFF_LEN;
		}
		
	}while((iniOff += decimRed) < SAMPLE_BUFF_DEEP);
	
	iniOff -= SAMPLE_BUFF_DEEP;
}

RAMFUNC void ACQ_irq_handler(void)
{	
	TEST_PIN_Set();
	
	AT91PS_SSC pSSC = AT91C_BASE_SSC;
	AT91PS_PDC pPDC = AT91C_BASE_PDC_SSC;
	uint32_t iStatus = pSSC->SSC_SR; 
	if((iStatus & AT91C_SSC_ENDRX) != 0) 
	{ 	//SSC PDC Buffers swap
		pPDC->PDC_RNPR = (uint32_t)rxBuff[firstBuffIdx]; 
		pPDC->PDC_RNCR = SAMPLE_BUFF_COUNT;
		
		if(++firstBuffIdx >= RX_BUFF_COUNT) firstBuffIdx = 0;
		
		if(firstBuffIdx > lastBuffIdx)
			ProcessNewFastSampleBuffer(rxBuff[firstBuffIdx], (RX_BUFF_COUNT - firstBuffIdx) * SAMPLE_BUFF_DEEP, rxBuff[0]);
		else
			ProcessNewFastSampleBuffer(rxBuff[firstBuffIdx], (RX_BUFF_COUNT - 2) * SAMPLE_BUFF_DEEP, rxBuff[0]);
			
		if(++lastBuffIdx >= RX_BUFF_COUNT) lastBuffIdx = 0;
		
		rxing = 1;
	}
		
	if((iStatus & AT91C_SSC_ENDTX) != 0){ 
		pPDC->PDC_TNPR = (uint32_t)txBuff;
		pPDC->PDC_TNCR = SAMPLE_BUFF_COUNT;
		
		txing = 1;
	}
	
	TEST_PIN_Clear();
}

#define ACQ_MODE_8B_20UV_256SPS 	0
#define ACQ_MODE_16B_05UV_1000SPS	1
#define ACQ_MODE_16B_05UV_256SPS	2
#define ACQ_MODE_COUNT				3

void ACQ_Init(char mode)
{
	uint32_t timer_per;
	uint16_t SampleRate;
	
	if(acqing) return;
	acq_mode = mode;
	acqing = 1;
	txing = rxing = 0;

	
	//Filters setup
	switch(mode){
	case ACQ_MODE_8B_20UV_256SPS:
		memcpy(decimCoef, decimFilter256, sizeof(decimFilter256));
		decimLen = sizeof(decimFilter256) / sizeof(int16_t);
		SampleRate = 12288;
		decimRed = 12288 / 256; //=48
		timer_per = 125;//128 para 12000sps, 125 para 12288sps
		recDataSize = 1;
		break;
	case ACQ_MODE_16B_05UV_1000SPS:
		memcpy(decimCoef, decimFilter1000, sizeof(decimFilter1000));
		decimLen = sizeof(decimFilter1000) / sizeof(int16_t);
		SampleRate = 12000;
		decimRed = 12000 / 1000; //=12
		timer_per = 128;//128 para 12000sps, 125 para 12288sps
		recDataSize = 2;
		break;
	case ACQ_MODE_16B_05UV_256SPS:
		memcpy(decimCoef, decimFilter256, sizeof(decimFilter256));
		decimLen = sizeof(decimFilter256) / sizeof(int16_t);
		SampleRate = 12288;
		decimRed = 12288 / 256; //=48
		timer_per = 125;//128 para 12000sps, 125 para 12288sps
		recDataSize = 1;
		break;
	default:
		return;
	}


	//Signal buffers setup
	recFillPtr16 = (int16_t*)recBuffers;
	recFillPtr8 = (int8_t*)recBuffers;
	recBuffId = 0;
	recFillLeft = REC_BUFF_LEN;
	recReadyBuff = NULL;

//new sequence (2007-04) to avoid problem with sequence of channels
	//ADC Command Tx Buffer Init
	uint16_t *ptr = txBuff;
	for(int i = SAMPLE_BUFF_DEEP; i; i--){ // 64 a 
		*ptr++ = (ADC_CONF_BASE | ADC_SEL_CH2) << 8;
		*ptr++ = (ADC_CONF_BASE | ADC_SEL_CH0) << 8;
		*ptr++ = (ADC_CONF_BASE | ADC_SEL_CH1) << 8;
	}

/*
//This buffer sequence caused channel 3 to appear in channel 1, channel 2 in 3 and 1 in 2
	//ADC Command Tx Buffer Init
	uint16_t *ptr = txBuff;
	for(int i = SAMPLE_BUFF_DEEP; i; i--){
		*ptr++ = (ADC_CONF_BASE | ADC_SEL_CH1) << 8;
		*ptr++ = (ADC_CONF_BASE | ADC_SEL_CH2) << 8;
		*ptr++ = (ADC_CONF_BASE | ADC_SEL_CH0) << 8;
	}
*/	
	
	//------ Codigo muy sensible!!! No alterar, epecialmente el orden!!!!
	//SSC init 
	AT91F_PIO_CfgPeriph( AT91C_BASE_PIOA, AT91C_PA16_TK | AT91C_PA17_TD | AT91C_PA18_RD | AT91C_PA20_RF, 0);
	AT91F_PMC_EnablePeriphClock(AT91C_BASE_PMC, 1 << AT91C_ID_SSC);
	AT91PS_SSC pSSC = AT91C_BASE_SSC; 
	pSSC->SSC_CR = AT91C_SSC_SWRST; 
	pSSC->SSC_TCMR =  AT91C_SSC_CKO_DATA_TX | (0x1 << 6) | AT91C_SSC_START_FALL_RF;
	pSSC->SSC_TFMR = 15 | AT91C_SSC_MSBF;//necesarios 16 bits para poder transferir la recepcion completa
	pSSC->SSC_RCMR = AT91C_SSC_CKI | (0x1 << 6) | AT91C_SSC_START_TX | (1 << 16);
	pSSC->SSC_RFMR = 15 | AT91C_SSC_MSBF;
	pSSC->SSC_CMR = (MCK_FREQ_KHZ / 2 + SSC_CLK_FREQ_KHZ - 1) / SSC_CLK_FREQ_KHZ; //round up
	AT91F_AIC_ConfigureIt ( AT91C_BASE_AIC, AT91C_ID_SSC, 4, 0, (void(*)(void))ACQ_irq_handler);
	AT91F_AIC_EnableIt (AT91C_BASE_AIC, AT91C_ID_SSC);
	pSSC->SSC_CR = AT91C_SSC_RXEN | AT91C_SSC_TXEN;

	//PDC Init 
	firstBuffIdx = 2;
	lastBuffIdx = 0;
	AT91PS_PDC pPDC = AT91C_BASE_PDC_SSC;
	pPDC->PDC_RPR = (uint32_t)rxBuff[0];
	pPDC->PDC_RCR = SAMPLE_BUFF_COUNT;
	pPDC->PDC_TPR = (uint32_t)txBuff;
	pPDC->PDC_TCR = SAMPLE_BUFF_COUNT;
	pPDC->PDC_RNPR = (uint32_t)rxBuff[1];
	pPDC->PDC_RNCR = SAMPLE_BUFF_COUNT;
	pPDC->PDC_TNPR = (uint32_t)txBuff;
	pPDC->PDC_TNCR = SAMPLE_BUFF_COUNT;
	pPDC->PDC_PTCR = AT91C_PDC_RXTEN | AT91C_PDC_TXTEN;

	pSSC->SSC_THR = (ADC_CONF_BASE | ADC_SEL_CH1) << 8;

	pSSC->SSC_IER =  AT91C_SSC_ENDTX | AT91C_SSC_ENDRX;
	//------- Fin codigo sensible.

	//Timer Init
	AT91F_PIO_CfgPeriph( AT91C_BASE_PIOA, 0, AD_CONV_PIN);
	AT91F_PMC_EnablePeriphClock(AT91C_BASE_PMC, 1 << AT91C_ID_TC1);
	AT91PS_TC pTC1 = AT91C_BASE_TC1;
	pTC1->TC_CMR = AT91C_TC_WAVE | AT91C_TC_CLKS_TIMER_DIV1_CLOCK | AT91C_TC_WAVESEL_UP_AUTO | AT91C_TC_ACPA_SET |
					AT91C_TC_ACPC_CLEAR;
	pTC1->TC_RC = timer_per;//128 para 12000sps(12x1000Hz), 125 para 12288sps(12x1024Hz)
	pTC1->TC_RA = 16+2; //tiempo para transferir 16bits + margen
	pTC1->TC_CCR = AT91C_TC_CLKEN | AT91C_TC_SWTRG;
	
} 

void ACQ_Stop(void)
{
	if(!acqing) return;
	
	//Timer Stop
	AT91PS_TC pTC1 = AT91C_BASE_TC1;
	pTC1->TC_CCR = AT91C_TC_CLKDIS;
	pTC1->TC_CMR = 0;
	AT91F_PMC_DisablePeriphClock(AT91C_BASE_PMC, 1 << AT91C_ID_TC1);

	//SSC Stop
	AT91F_AIC_DisableIt (AT91C_BASE_AIC, AT91C_ID_SSC);
	AT91PS_SSC pSSC = AT91C_BASE_SSC;
	pSSC->SSC_IDR =  AT91C_SSC_ENDTX | AT91C_SSC_ENDRX;
	pSSC->SSC_CR = AT91C_SSC_SWRST;
	pSSC->SSC_CR = AT91C_SSC_RXDIS | AT91C_SSC_TXDIS;
	pSSC->SSC_TCMR =  0;
	pSSC->SSC_TFMR = 0;
	pSSC->SSC_RCMR = 0;
	pSSC->SSC_RFMR = 0;
	pSSC->SSC_CMR = 0;
	
	//PDC Stop
	AT91PS_PDC pPDC = AT91C_BASE_PDC_SSC;
	pPDC->PDC_PTCR = AT91C_PDC_RXTDIS | AT91C_PDC_TXTDIS;
	AT91F_PMC_DisablePeriphClock(AT91C_BASE_PMC, 1 << AT91C_ID_SSC);
	
	txing = rxing = 0;
	acqing = 0;

}

void ACQ_Poll(void)//Parche para asegurar que arranca la adquisiscion, debe correr periodicamente para checkear
{	
	if(acqing && (!txing || !rxing))
	{	acqing = 0;
		ACQ_Init(acq_mode);
	}
	if(!acqing && (txing || rxing))
	{	acqing = 1;
		ACQ_Stop();
	}
}

//-------------------------------------------------------------------------
void SystemInit(void)
{
	//Minimum power settings
	//Voltage regulator is in Low-power mode.
	*AT91C_VREG_MR = 1;
	//Brown Out Detector is de-activated. --> no es encesario ya que consume menos de 20uA, ademas de darle cierta confiabilidad al sistema.
	//Flash is in standby mode. --> se logra corriendo desde ram y no de flash
	//ARM Core in idle mode. --> se logra poniendo en idle el core el mayor tiempo posible en el main loop
	//MCK @ 500Hz. --> no se puede, el clock ya esta fijado por la aplicacion
	//Analog-to-Digital Converter de-activated.
	*AT91C_ADC_MR |= (1<<5);
	//USB transceiver disabled.
	*AT91C_PMC_PCER = (1<<AT91C_ID_UDP);//USB Clock enabled
	*AT91C_UDP_TXVC = (1<<8); //USB Transceiver disabled
	*AT91C_PMC_SCDR = (1<<7); //48MHz USB clock disabled
	//DDM and DDP pins connected to ground. --> resuelto por hard, lineas no flotantes.
	//All peripheral clocks de-activated.
	*AT91C_PMC_PCDR = 0xFFFFFFFF;
	
	//Ext Reset desactivado. por confiabilidad para evitar spickes por ESD.
	*AT91C_RSTC_RMR = (*AT91C_RSTC_RMR & ~((1<<0) | (1<<4))) | (0xA5 << 24);
	
	//Eneble IO Port Clock
	AT91F_PIOA_CfgPMC();
	
	//Timer periodico PIT @ 10ms  PITC = Periodic Interval Timer Controller 
	AT91F_PITC_CfgPMC();
	AT91F_PITInit( AT91C_BASE_PITC, 10, MCK_FREQ_KHZ);
	AT91F_PITEnableInt( AT91C_BASE_PITC); 
	// AIC = Advanced Interrupt Controller
	AT91F_AIC_ConfigureIt ( AT91C_BASE_AIC, AT91C_ID_SYS, 4, 0, (void(*)(void))Pit_irq_handler);
	AT91F_AIC_EnableIt (AT91C_BASE_AIC, AT91C_ID_SYS);
	
	//display and buffer initialization
	GLCD_Init();
	
	//Buttons PIO set
	AT91F_PIO_CfgInput(AT91C_BASE_PIOA, BT_ALL_BT);

	//POW FAIL PIO set
	AT91F_PIO_CfgInput(AT91C_BASE_PIOA, POW_FAIL_PIN);
	
	//pullups
	AT91F_PIO_CfgPullup( AT91C_BASE_PIOA, AT91C_PA3_TWD | AT91C_PA4_TWCK | BT_ALL_BT | AT91C_PA18_RD | AT91C_PA16_TK | POW_FAIL_PIN);
	
	//RTC Setup
	RTC_PowOn();

	//Test Pin Output
	AT91F_PIO_CfgOutput(AT91C_BASE_PIOA, TEST_PIN);
	
	//ADC Settings
	*AT91C_ADC_MR = AT91C_ADC_SLEEP_MODE | (ADC_PRESCAL << 8) | (ADC_STARTUP << 16) | (ADC_SHTIM << 24);

	//SD Power Off
	AT91F_PIO_CfgOutput(AT91C_BASE_PIOA, SD_POW);
	AT91F_PIO_SetOutput(AT91C_BASE_PIOA, SD_POW);
	
	Get_Config();
	
	if (ReadVoltage(4)<=1100) //New battery is not OK
	{	//show message in infinite loop			
		Low_Bat_Screen1();
		for(;;);
	}
	else
	{	//SD Power
		AT91F_PIO_CfgOutput(AT91C_BASE_PIOA, SD_POW);
		AT91F_PIO_ClearOutput(AT91C_BASE_PIOA, SD_POW);
	}
	
}
//*--------------------------------------------------------------------------------------
//* Function Name       : Main
//* Object              : Application entry point
//* Input Parameters    : none.
//* Output Parameters   : none.
//*--------------------------------------------------------------------------------------
int main(void)
{	
	SystemInit();
 	//=====  CODE ASSOCIATED TO THE APPLICATION MODULE  ================
	appInit();
	
	for(;;)			// (PMC) System Clock Disable Register
	{	while(!go_on) *AT91C_PMC_SCDR = 1;//Processor clock disable --> IDLE
		go_on = 0;
		
		//NOTE: if necessary, the ReadButtons function could be moved to the
		//Tick Timer Interrupt Routine
		//ReadButtons(); moved at tick timer interrup ruotine when check_ProcessedStudy(); was added   
		
		//PollBuzzer(); moved at tick timer interrup ruotine when instructions at was added   
		
		
		//Following function (patch) provides robustness to guarantee acquisition active
		ACQ_Poll();
		
		if (ReadVoltage(4)<=800) //Former battery fail
		{	//to finish acquisition and to record data in SD
			Record_Ended=1;
			Study_Finished=0;
			application();
			//SD power off
			AT91F_PIO_CfgOutput(AT91C_BASE_PIOA, SD_POW);
			AT91F_PIO_SetOutput(AT91C_BASE_PIOA, SD_POW);
			//show message in infinite loop			
			Low_Bat_Screen2();
			for(;;);
		} 
		
		if (ECGStored) check_ProcessedStudy();
		else application(); 
		
	}
	//==================================================================
	
	return 0;
}

/*=====  IMPORTANT COMMENTS ON THE USE OF SYSTEM FUNCTIONS AND FEATURES  ================
# VARIABLES STORED IN FLASH MEMORY (NON VOLATILE VARIABLES)
To store and retrieve the variable "flash_var", it is possible to do the following:

DEFINITION
	const int flash_var = 0;
	//defines a variable INT in FLASH (const attribute) with intial value 0
	int ram_var;
	//defines a variable INT in RAM. It must have the same type of the FLASH variable
Note: the type may also be a Structure
.
FLASH TO RAM
	int * pFlash_var = (int *)&flash_var;
	//cast a pointer to the FLASH variable
	ram_var = *pFlash_var;
	//loads the RAM variable with the contents of the FLASH variable
Note: Const-Type Flash variables should be accessed by means of a pointer and not directly,
since the compiler assumes that their did not change, and assigns fixed values during
compilation time. If the flash variable type is other, then the pFlash_var pointer type
should be defined in accordance with that
.
RAM TO FLASH
	FLASH_WriteBuff(pFlash_var, &ram_var, sizeof(ram_var));
Note: The function FLASH_WriteBuff(void *dest, void *src, int len) operates as the standard
C-function memcpy(...). "dest" has to be a pointer to the flash area, either a const-type
variable or structure, or an address chosen randomly between 0x100000 and 0x100000+FLASH_SIZE.
It is preferable to allocate the flash variables at the end of the Flash Area.
.
FLASH TO RAM and RAM TO FLASH with explicit indication of position
	int * pFlash_var = (int *)(FLASH_END + 1 - FLASH_PAGE_SIZE);//casting of pointer
.
	int ram_var = *pFlash_var;
or	
	memcpy(&ram_var, pFlash_var, sizeof(ram_var));
.
	FLASH_WriteBuff(pFlash_var, &ram_var, sizeof(ram_var));
*/

