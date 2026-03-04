#include "sys.h"
#include "delay.h"
#include "adc.h"
#include "gpio.h"
#include "OLED_I2C.h"
#include "timer.h"
#include "dht11.h"
#include "esp8266.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

char display[16];
unsigned char setn=0;//记录设置键按下的次数
unsigned char temperature=0;
unsigned char humidity=0;
unsigned char setTempValue=35;        //温度设置值
unsigned int  light=0;
unsigned int  setSoilMoisture=10;
unsigned int  soilMoisture;           //土壤湿度
unsigned char setLightValue=20;       //光照设置值

bool shuaxin  = 0;
bool shanshuo = 0;
bool sendFlag = 1;

void InitDisplay(void)   //初始化显示
{
	  unsigned char i=0;
	  for(i=0;i<4;i++)OLED_ShowCN(i*16,0,i+0,0);//显示中文：环境温度
	  for(i=0;i<4;i++)OLED_ShowCN(i*16,2,i+4,0);//显示中文：环境湿度
	 
    OLED_ShowChar(64,4,':',2,0);
	  OLED_ShowChar(64,6,':',2,0);
}

void displayDHT11TempAndHumi(void)  //显示环境温湿度
{
		DHT11_Read_Data(&temperature,&humidity);
	  
		OLED_ShowCentigrade(96, 0);
		OLED_ShowChar(80,2,humidity/10+'0',2,0);
		OLED_ShowChar(88,2,humidity%10+'0',2,0);
		OLED_ShowChar(96,2,'%',2,0);
}

void displayLight(void)//显示光强度
{
		u16 test_adc=0;
	
	  /////////////获取光线值
	  test_adc = Get_Adc_Average(ADC_Channel_9,10);//读取通道9的10次AD平均值
		light = 99-test_adc*99/4096;//转换成0-99百分比
		light = light >= 99? 99: light;//最大只能到百分之99
	 
	  OLED_ShowChar(96,6,'%',2,0);
}

void displaySoilMoisture(void)//显示土壤湿度
{

	   soilMoisture = 100-(Get_Adc_Average(ADC_Channel_8,10)*99/4096);
	   if(soilMoisture>99)soilMoisture=99;
 
  	 OLED_ShowChar(96,4,'%',2,0);
}

void displaySetValue(void)  //显示设置的值
{
		if(setn == 1)
		{
				OLED_ShowChar(60,4,setSoilMoisture/10+'0',2,0);
				OLED_ShowChar(68,4,setSoilMoisture%10+'0',2,0);
				OLED_ShowChar(76,4,'%',2,0);
		}
		if(setn == 2)
		{
				OLED_ShowChar(60,4,setTempValue/10+'0',2,0);
				OLED_ShowChar(68,4,setTempValue%10+'0',2,0);
				OLED_ShowCentigrade(76, 4);
		}
		if(setn == 3)
		{
				OLED_ShowChar(60,4,setLightValue/10+'0',2,0);
				OLED_ShowChar(68,4,setLightValue%10+'0',2,0);
				OLED_ShowChar(76,4,'%',2,0);
		}
}

void keyscan(void)   //按键扫描
{
	 u8 i;
	
	 if(KEY1 == 0) //设置
	 {
			delay_ms(20);
		  if(KEY1 == 0)
			{
				  while(KEY1 == 0);
				  BEEP=0;
				  setn ++;
				  
					displaySetValue();
					if(setn > 3)
					{
						  setn = 0;
							OLED_CLS();    //清屏
						  InitDisplay();
					}
			}
	 }
	 if(KEY2 == 0) //加
	 {
			delay_ms(20);
		  if(KEY2 == 0)
			{
				  while(KEY2 == 0);
				 
					displaySetValue();
			}
	 }
	 if(KEY3 == 0) //减
	 {
			delay_ms(20);
		  if(KEY3 == 0)
			{
				  while(KEY3 == 0);
				 
					displaySetValue();
			}
	 }
}

void UsartSendReceiveData(void)
{
		unsigned char *dataPtr = NULL;
		char *str1=0,i;
	  int  setValue=0;
	  char setvalue[5]={0};
	  char SEND_BUF[100];
	
	  dataPtr = ESP8266_GetIPD(0);   //接收数据
		if(dataPtr != NULL)
		{
				   BEEP = 1;
						delay_ms(80);
					  BEEP = 0;
					
						str1 = strstr((char *)dataPtr,"light:");
					  
					  while(*str1 < '0' || *str1 > '9')    //判断是不是0到9有效数字
						{
								str1 = str1 + 1;
						}
						i = 0;
						while(*str1 >= '0' && *str1 <= '9')        //判断是不是0到9有效数字
						{
								setvalue[i] = *str1;
								i ++; str1 ++;
						}
						setValue = atoi(setvalue);
						setLightValue = setValue;    //设置的光照值
					  displaySetValue();
					}
}

int main(void)
{
		delay_init();	           //延时函数初始化	 
    NVIC_Configuration();	   //中断优先级配置
	  
	  OLED_CLS();              //清屏
	  KEY_GPIO_Init();        //按键引脚初始化    
	  OLED_ShowStr(0, 2, "   loading...   ", 2,0);//显示加载中
    ESP8266_Init();       //ESP8266初始化
	  MOTOR_GPIO_Init();
	  while(DHT11_Init())
		{
				OLED_ShowStr(0, 2, "  DHT11 Error!  ", 2,0);//显示DHT11错误！
			  delay_ms(500);
		}
		OLED_CLS();              //清屏
	  InitDisplay();
	  TIM3_Init(99,719);   //定时器初始化，定时1ms
		//Tout = ((arr+1)*(psc+1))/Tclk ; 
		//Tclk:定时器输入频率(单位MHZ)
		//Tout:定时器溢出时间(单位us)
		while(1)
		{ 
			   keyscan();  //按键扫描
			   
			   if(setn == 0)     //不在设置状态下
				 {
						 if(shuaxin == 1)        //大概500ms刷新一下
						 { 
								 shuaxin = 0;
								 displayDHT11TempAndHumi();
							   displaySoilMoisture();
								 displayLight();

								 if(temperature>=setTempValue)MOTOR=1;else 	 MOTOR=0;   //开风扇
							 
							   if(light<=setLightValue || soilMoisture<=setSoilMoisture || temperature>=setTempValue)BEEP=1; else BEEP=0;
						 }
				 }
				 UsartSendReceiveData();   //串口发送接收数据
			   delay_ms(20);
		}
}

void TIM3_IRQHandler(void)//定时器3中断服务程序，用于记录时间
{ 
	  static u16 timeCount1 = 0;
	  static u16 timeCount2 = 0;
	
		if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) //检查指定的TIM中断发生与否:TIM 中断源 
		{ 
				TIM_ClearITPendingBit(TIM3, TIM_IT_Update); //清除中断标志位  

			  timeCount1 ++;
			  timeCount2 ++;
			  if(timeCount1 >= 300)  //300ms
				{
						timeCount1 = 0;
					  shanshuo = !shanshuo;
					  shuaxin = 1;
				}
			  if(timeCount2 >= 800)  //800ms
				{
						timeCount2 = 0;
					  sendFlag = 1;
				}
	  }
}

