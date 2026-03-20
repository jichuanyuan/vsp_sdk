#include <autoconf.h>
#include <common.h>
#include <driver/i2c.h>

/**************************************************/
//Revision：1.4.4.1.0403
//说明01:Master模式下的NFS格式需要手动调节LRCK分频
//说明02:需要先配置IIS后在配置IIC，如果在没有IIS时钟的情况下配置IIC则需要有IIS后在走下RESET复位操作防止工作异常
//说明03:NFS模式下 RATIO为实际的MCLK/LRCK计算，并且手动修改0x08高四位为对应CH数
//说明04:DMIC使用注意：正常DMICCLK固定为标准的128*LRCK频率，配置DoubleSpeed后固定频率为64*LRCK频率，按照实际LRCK频率和DMIC工作频率适配(DMIC频率一般为1M~4M之间)
/**************************************************/

/***************参数定义***************/
#define CHIPID				0x72100			//Read 0x3D/3E/3F == 0x72100X，判断IC型号是否为ES7210
#define STATEconfirm		0x0B			//状态机确认 回读STATEconfirm的寄存值是否为02，确认IC正常工作状态

#define NORMAL_I2S			0x00
#define NORMAL_LJ			0x01
#define NORMAL_DSPA			0x03
#define NORMAL_DSPB			0x23
#define TDM_1LRCK_DSPA		0x10
#define TDM_1LRCK_DSPB		0x11
#define TDM_1LRCK_I2S		0x12
#define TDM_1LRCK_LJ		0x13
#define TDM_NLRCK_DSPA		0x14
#define TDM_NLRCK_DSPB		0x15
#define TDM_NLRCK_I2S		0x16
#define TDM_NLRCK_LJ		0x17
#define Format_Len24		0x00
#define Format_Len20		0x01
#define Format_Len18		0x02
#define Format_Len16		0x03
#define Format_Len32		0x04

#define VDDA_3V3			0x00
#define VDDA_1V8			0x01
#define MCLK_PIN			0x00
#define SCLK_PIN			0x01
/***************参数定义***************/

/***************参数选择***************/
#define Device 				ES7210			//产品选择ES7210
#define CHANNELS_MAX		2				//TDM_NFS模式下配置,多少CH做级联,偶数,其他模式下默认2即可
#define MSMode_MasterSelOn	0				//产品主从模式选择:默认选择0为SlaveMode,打开为1选择MasterMode
#define Ratio 				256				//实际Ratio=MCLK/LRCK比率，需要和实际时钟比例匹配
#define Format 				TDM_1LRCK_DSPA		//数据格式选择,需要和实际时序匹配
#define Format_Len			Format_Len16	//数据长度选择,需要和实际时序匹配
#define SCLK_DIV			4				//SCLK分频选择:(选择范围1~127),SCLK=MCLK/SCLK_DIV
#define SCLK_INV			0				//默认对齐方式为下降沿,1为上升沿对齐,需要和实际时序匹配
#define MCLK_SOURCE			MCLK_PIN		//是否硬件没接MCLK需要用SCLK当作MCLK
#define DoubleSpeed			0				//高采样率下配置DoubleSpeed才能工作(ES7210超过48K,ES7210L超过96K)

#define VDDA_VOLTAGE		VDDA_3V3		//模拟电压选择为3V3还是1V8,需要和实际硬件匹配
#define ADC_PGA_GAIN		0				//ADC模拟增益:(选择范围0~14),具体对应关系见相应DS说明
#define ADC_Volume			191				//ADC数字增益:(选择范围0~255),191:0DB,±0.5dB/Ste调试
#define Dmic_Selon 			0				//DMIC选择:默认选择关闭0,打开为1
#define Dmic_GAIN 			0				//DMIC增益:(选择范围0~7),6dB/Step
/***************参数选择***************/

static char chip_address = 0;
static int bus_id = 1;

void I2CWRNBYTE_CODEC(unsigned int reg, unsigned char data)
{
    int ret = gx_i2c_tx(bus_id, chip_address, reg, &data, 1);
    printf ("#0x%x,tx %x -- ret: %d\n", reg, data, ret);
}

void ES7210_ADC(unsigned int i2c_bus, char i2c_addr)
{
	chip_address = i2c_addr;
    bus_id = i2c_bus;

	I2CWRNBYTE_CODEC(0x00,0xFF);
	I2CWRNBYTE_CODEC(0x00,0x32);
	I2CWRNBYTE_CODEC(0x09,0x20);
	I2CWRNBYTE_CODEC(0x0A,0x10);
	I2CWRNBYTE_CODEC(0x23,0x2A);
	I2CWRNBYTE_CODEC(0x22,0x0A);
	I2CWRNBYTE_CODEC(0x21,0x2A);
	I2CWRNBYTE_CODEC(0x20,0x0A);

/***************模式选择***************/
	I2CWRNBYTE_CODEC(0x08,(CHANNELS_MAX<<3) + (SCLK_INV<<3) + 0x04 + (DoubleSpeed<<1));
	if(Format == TDM_1LRCK_DSPA)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x03);
		I2CWRNBYTE_CODEC(0x12,0x01);
	}
	if(Format == TDM_1LRCK_DSPB)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x23);
		I2CWRNBYTE_CODEC(0x12,0x01);
	}
	if(Format == TDM_1LRCK_I2S)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x00);//
		I2CWRNBYTE_CODEC(0x12,0x02);
	}
	if(Format == TDM_1LRCK_LJ)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x01);//
		I2CWRNBYTE_CODEC(0x12,0x02);
	}
	if(Format == TDM_NLRCK_DSPA)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x03);
		I2CWRNBYTE_CODEC(0x12,0x03);//N TDMIN 后1P配置 没标志位
		I2CWRNBYTE_CODEC(0x12,0x07);//N TDMIN 第1P配置 开启标志位识别
	}
	if(Format == TDM_NLRCK_DSPB)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x23);
		I2CWRNBYTE_CODEC(0x12,0x03);//N TDMIN 后3P配置 没标志位
		I2CWRNBYTE_CODEC(0x12,0x07);//N TDMIN 第1P配置 开启标志位识别
	}
	if(Format == TDM_NLRCK_I2S)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x00);
		I2CWRNBYTE_CODEC(0x12,0x03);//N TDMIN 后1P配置 没标志位
		I2CWRNBYTE_CODEC(0x12,0x07);//N TDMIN 第1P配置 开启标志位识别
	}
	if(Format == TDM_NLRCK_LJ)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x01);
		I2CWRNBYTE_CODEC(0x12,0x03);//N TDMIN 后3P配置 没标志位
		I2CWRNBYTE_CODEC(0x12,0x07);//N TDMIN 第1P配置 开启标志位识别
	}
	if(Format == NORMAL_I2S)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x00);
		I2CWRNBYTE_CODEC(0x12,0x00);
	}
	if(Format == NORMAL_LJ)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x01);
		I2CWRNBYTE_CODEC(0x12,0x00);
	}
	if(Format == NORMAL_DSPA)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x03);
		I2CWRNBYTE_CODEC(0x12,0x00);
	}
	if(Format == NORMAL_DSPB)
	{
		I2CWRNBYTE_CODEC(0x11,(Format_Len<<5) + 0x23);
		I2CWRNBYTE_CODEC(0x12,0x00);
	}
/***************模式选择***************/

	I2CWRNBYTE_CODEC(0x40,0xE3 - (0x34*VDDA_VOLTAGE));//3V3下配置E3，1V8配置AF

	I2CWRNBYTE_CODEC(0x14,0x3C);
	I2CWRNBYTE_CODEC(0x15,0x3C);

	I2CWRNBYTE_CODEC(0x17,0x00);
	I2CWRNBYTE_CODEC(0x41,0x70);
	I2CWRNBYTE_CODEC(0x42,0x70);
	I2CWRNBYTE_CODEC(0x47,0x08);
	I2CWRNBYTE_CODEC(0x48,0x08);
	I2CWRNBYTE_CODEC(0x49,0x08);
	I2CWRNBYTE_CODEC(0x4A,0x08);

	if(Dmic_Selon == 1)
	{
		I2CWRNBYTE_CODEC(0x10,0xC0 + (Dmic_GAIN<<3) + Dmic_GAIN);
	}
	//ADC GAIN
	I2CWRNBYTE_CODEC(0x43,0x10 + ADC_PGA_GAIN);
	I2CWRNBYTE_CODEC(0x44,0x10 + ADC_PGA_GAIN);
	I2CWRNBYTE_CODEC(0x45,0x10 + ADC_PGA_GAIN);
	I2CWRNBYTE_CODEC(0x46,0x10 + ADC_PGA_GAIN);
	//ADC GAIN
	//ADC Volume
	I2CWRNBYTE_CODEC(0x1B,ADC_Volume);
	I2CWRNBYTE_CODEC(0x1C,ADC_Volume);
	I2CWRNBYTE_CODEC(0x1D,ADC_Volume);
	I2CWRNBYTE_CODEC(0x1E,ADC_Volume);
	//ADC Volume

//这里的Ratio是指的实际的Ratio
//只是在使用TDMIN-NFS的扩展TDMIN格式下：比如 12M288-48K 6CH,实际的LRCK为16K Ratio=12m288/16=768

	I2CWRNBYTE_CODEC(0x03,SCLK_DIV);		//SCLK DIV
	I2CWRNBYTE_CODEC(0x04,(Ratio>>8));		//LRCK DIV
	I2CWRNBYTE_CODEC(0x05,(Ratio & 0xFF));	//LRCK DIV
	I2CWRNBYTE_CODEC(0x06,0x00);


	if( Ratio == 3000 )//MCLK/LRCK=3000,24M-8K
	{	//48K下 必须使用DoubleSpeed=1 并且DVDD=3V3 不然无法正常工作
		I2CWRNBYTE_CODEC(0x02,0x0F);//3000 *4/15=800
		I2CWRNBYTE_CODEC(0x07,0x32);//800
	}
	if( Ratio == 2400 )//MCLK/LRCK=2400
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x85);	}//2400 /5=480
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x8A);	}//2400 /10=240
		I2CWRNBYTE_CODEC(0x07,0x1E);//480
	}
	if( Ratio == 2048 )//MCLK/LRCK=2048
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x84);	}
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x88);	}
		I2CWRNBYTE_CODEC(0x07,0x20);
	}
	if( Ratio == 1600 )//MCLK/LRCK=1600
	{	//48K下 必须使用DoubleSpeed=1 并且DVDD=3V3 不然无法正常工作
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x82);	}//1600/2=800
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x84);	}//1600/4=400
		I2CWRNBYTE_CODEC(0x07,0x32);//OSR=800
	}
	if (Ratio == 1500 )//MCLK/LRCK=1500
	{	//48K下 必须使用DoubleSpeed=1 并且DVDD=3V3 不然无法正常工作
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x4F);	}//1500 *8/15=800
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x0F);	}//1500 *4/15=400
		I2CWRNBYTE_CODEC(0x07,0x32);//800
	}
	if( Ratio == 1200 )//MCLK/LRCK=1200
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0xC5);	}//1200 *2/5=480
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x85);	}//1200 *1/5=240
		I2CWRNBYTE_CODEC(0x07,0x1E);//480
	}
	if( Ratio == 1024 )//MCLK/LRCK=1024
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x82);	}
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x84);	}
		I2CWRNBYTE_CODEC(0x07,0x20);
	}
	if( Ratio == 800 )//MCLK/LRCK=800
	{	//48K下 必须使用DoubleSpeed=1 并且DVDD=3V3 不然无法正常工作
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x81);	}//800/1=800
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x82);	}//800/2=400
		I2CWRNBYTE_CODEC(0x07,0x32);//OSR=800
	}
	if( Ratio == 768 )//MCLK/LRCK=768
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0xC3);	}//768 *2/3=512
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x83);	}//768 *1/3=256
		I2CWRNBYTE_CODEC(0x07,0x20);
	}
	if( Ratio == 600 )//MCLK/LRCK=600
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x05);	}//600 *4/5=480
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0xC5);	}//600 *2/5=240
		I2CWRNBYTE_CODEC(0x07,0x1E);//480
	}
	if( Ratio == 512 )//MCLK/LRCK=512
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x81);	}//800/1=800
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x82);	}//800/2=400
		I2CWRNBYTE_CODEC(0x07,0x20);
	}
	if( Ratio == 500 )//MCLK/LRCK=500
	{	//48K下 必须使用DoubleSpeed=1 并且DVDD=3V3 不然无法正常工作
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x45);	}//500 *8/5=800
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x05);	}//500 *4/5=400
		I2CWRNBYTE_CODEC(0x07,0x32);//OSR=800
	}
	if( Ratio == 400 )//MCLK/LRCK=400
	{	//48K下 必须使用DoubleSpeed=1 并且DVDD=3V3 不然无法正常工作
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0xC1);	}//400*2=800
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x81);	}//400*1=400
		I2CWRNBYTE_CODEC(0x07,0x32);//OSR=800
	}
	if( Ratio == 384 )//MCLK/LRCK=384
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x03);	}//384 *4/3=512
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0xC3);	}//384 *2/3=256
		I2CWRNBYTE_CODEC(0x07,0x20);
	}
	if( Ratio == 256 )//MCLK/LRCK=256
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0xC1);	}//256*2=512
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x81);	}//256*1=256
		I2CWRNBYTE_CODEC(0x07,0x20);
	}
	if( Ratio == 250 )//MCLK/LRCK=250
	{	//48K下 必须使用DoubleSpeed=1 并且DVDD=3V3 不然无法正常工作
		I2CWRNBYTE_CODEC(0x02,0x45);//250 *8/5=400
		I2CWRNBYTE_CODEC(0x07,0x32);//OSR=800
	}
	if( Ratio == 192 )//MCLK/LRCK=192
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x43);	}//192 *8/3=512
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x03);	}//192 *4/3=256
		I2CWRNBYTE_CODEC(0x07,0x20);
	}
	if( Ratio == 128 )//MCLK/LRCK=128
	{
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x01);	}//128*4=512
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0xC1);	}//128*2=256
		I2CWRNBYTE_CODEC(0x07,0x20);
	}
	if( Ratio == 64 )//MCLK/LRCK=64
	{//8K采样率下频率太低注意DVDD接1V8
		if( DoubleSpeed == 0 )	{	I2CWRNBYTE_CODEC(0x02,0x41);	}//64*8=512
		if( DoubleSpeed == 1 )	{	I2CWRNBYTE_CODEC(0x02,0x01);	}//64*4=256
		I2CWRNBYTE_CODEC(0x07,0x20);
	}
	if( Ratio == 32 )//MCLK/LRCK=32 PS:32FS下 DoubleSpeed必须配置1
	{//频率太低注意DVDD接1V8
		I2CWRNBYTE_CODEC(0x02,0x41);
		I2CWRNBYTE_CODEC(0x07,0x20);
	}

	I2CWRNBYTE_CODEC(0x4B,0x0F);
	I2CWRNBYTE_CODEC(0x4C,0x0F);

	I2CWRNBYTE_CODEC(0x01,0x20 + (0x20*MSMode_MasterSelOn));
	I2CWRNBYTE_CODEC(0x08,0x14 + (SCLK_INV<<3) + (DoubleSpeed<<1) + MSMode_MasterSelOn);
	I2CWRNBYTE_CODEC(0x00,0x71);
	I2CWRNBYTE_CODEC(0x00,0x01);
}

void ES7210_Powerdown(void)//待机配置(0UA)--搭配ES7210_Resume(void)//恢复配置
{
	I2CWRNBYTE_CODEC(0x06,0x00);
	I2CWRNBYTE_CODEC(0x4B,0xFF);
	I2CWRNBYTE_CODEC(0x4C,0xFF);
	I2CWRNBYTE_CODEC(0x0B,0xD0);
	I2CWRNBYTE_CODEC(0x40,0x80);
	I2CWRNBYTE_CODEC(0x01,0x7F);
	I2CWRNBYTE_CODEC(0x06,0x07);
	I2CWRNBYTE_CODEC(0x43,0x00);
	I2CWRNBYTE_CODEC(0x44,0x00);
	I2CWRNBYTE_CODEC(0x45,0x00);
	I2CWRNBYTE_CODEC(0x46,0x00);
}

void ES7210_Resume(void)//恢复配置(未下电)--搭配ES7210_Standby(void)
{
	I2CWRNBYTE_CODEC(0x43,0x10);
	I2CWRNBYTE_CODEC(0x44,0x10);
	I2CWRNBYTE_CODEC(0x45,0x10);
	I2CWRNBYTE_CODEC(0x46,0x10);
	I2CWRNBYTE_CODEC(0x06,0x00);
	I2CWRNBYTE_CODEC(0x01,0x20);
	I2CWRNBYTE_CODEC(0x40,0x42);
	I2CWRNBYTE_CODEC(0x0B,0x02);
	I2CWRNBYTE_CODEC(0x4B,0x00);
	I2CWRNBYTE_CODEC(0x4C,0x00);
}

void ES7210_Reset(void)//后提供IIS时钟后需要额外配置
{
	I2CWRNBYTE_CODEC(0x00,0x71);
	I2CWRNBYTE_CODEC(0x00,0x01);
}
