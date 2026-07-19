/*
 * @Author: nnnaaawww66 3395320984@qq.com
 * @Date: 2026-07-07 21:43:27
 * @LastEditors: nnnaaawww66 3395320984@qq.com
 * @LastEditTime: 2026-07-07 21:48:37
 * @FilePath: \Projects\oled\oled\oled.c
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "oled.h"
#include "stdlib.h"
#include "oledfont.h"
#include "ti_msp_dl_config.h"
#include <stdarg.h> // 必须包含这个，用于可变参数
#include <stdio.h>  // 必须包含这个，用于 vsnprintf

#define OLED_MAX_LINE_CHARS 16 // 假设你的字库是 8x16 (16像素高)，128宽的屏幕一行最多16个字符
static uint8_t oled_cursor_x = 0;
static uint8_t oled_cursor_y = 0;


/**
 * @param row    行号 (输入 1-4)
 * @param col    列号 (输入 1-16)
 * @param format 格式化字符串 注意：：：如果要输入0启用续打印功能，要把刷新函数注释掉然后手动添加，否则会闪烁
 */
void OLED_printf(uint8_t row, uint8_t col, const char *format, ...)
{
    uint8_t x, y;

    // 如果传入的行或列为 0，视为续打模式；否则按 1-based 坐标换算
    if (row == 0 || col == 0) {
        x = oled_cursor_x;
        y = oled_cursor_y;
    } else {
        x = (col - 1) * 8;
        y = (row - 1) * 16;
    }

    char buffer[32];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    // 清除该行从当前 x 开始到右边缘的内容
    uint8_t clear_x = x;
    while (clear_x < 128) {
        OLED_ShowChar(clear_x, y, ' ', 16, 1);
        clear_x += 8;
    }

    // 打印内容
    uint8_t i = 0;
    while (buffer[i] != '\0') {
        if (buffer[i] == '\n') {
            x = 0;
            y += 16;
        } else {
            OLED_ShowChar(x, y, buffer[i], 16, 1);
            x += 8;
        }

        if (x >= 128) {
            x = 0;
            y += 16;
        }
        if (y >= 64) y = 0;
        
        i++;
    }

    oled_cursor_x = x;
    oled_cursor_y = y;

	OLED_Refresh();//注：如果要输入0启用续打印功能，要把刷新函数注释掉然后手动添加到调用该函数之后
}
/**
 * @brief  像 printf 一样在 OLED 上打印格式化字符串
 * @param  x: 起始 X 坐标 (0~127)。如果传入 255，则使用内部光标自动换行。
 * @param  y: 起始 Y 坐标 (0~7，假设是 8行 16像素字体)。
 * @param  format: 格式化字符串 (如 "num:%d", "pos:%.2f")
 * @param  ...: 可变参数
 */
void oled_printf(uint8_t x, uint8_t y, const char *format, ...)
{
    char buffer[128];
    va_list args;
    
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (x >= 128) {
        x = oled_cursor_x;
        y = oled_cursor_y;
    }

    // ===== 先清除这一行从 x 开始的所有字符 =====
    uint8_t clear_x = x;
    while (clear_x < 128) {
        OLED_ShowChar(clear_x, y, ' ', 16, 1);
        clear_x += 8;
    }

    // ===== 再打印新内容 =====
    uint8_t i = 0;
    while (buffer[i] != '\0') {
        if (buffer[i] == '\n') {
            x = 0;
            y += 2;
            i++;
            continue;
        }
        OLED_ShowChar(x, y, buffer[i], 16, 1);
        x += 8;
        if (x >= 128) {
            x = 0;
            y += 2;
        }
        if (y >= 64) y = 0;
        i++;
    }

    oled_cursor_x = x;
    oled_cursor_y = y;
}

u8 OLED_GRAM[144][8];

static u8 OLED_I2C_WaitIdle(void)
{
	u32 timeout = 200000;

	while (timeout--)
	{
		u32 status = DL_I2C_getControllerStatus(OLED_I2C_INST);
		if (status & DL_I2C_CONTROLLER_STATUS_IDLE)
		{
			if (status & DL_I2C_CONTROLLER_STATUS_ERROR)
			{
				DL_I2C_resetControllerTransfer(OLED_I2C_INST);
			}
			return 1U;
		}
	}

	DL_I2C_resetControllerTransfer(OLED_I2C_INST);
	return 0U;
}

static u8 OLED_I2C_WriteBufferOnce(u8 targetAddr, u8 control, u8 *buffer, u16 length)
{
	u8 tx_buf[130];
	u16 total;
	u16 sent = 0;
	u16 written;
	u16 i;
	u32 timeout;

	if (!OLED_I2C_WaitIdle())
	{
		return 0U;
	}

	total = length + 1U;
	tx_buf[0] = control;
	for (i = 0; i < length; i++)
	{
		tx_buf[i + 1] = buffer[i];
	}

	sent = DL_I2C_fillControllerTXFIFO(OLED_I2C_INST, &tx_buf[0], total);

	DL_I2C_startControllerTransferAdvanced(
		OLED_I2C_INST,
		targetAddr,
		DL_I2C_CONTROLLER_DIRECTION_TX,
		total,
		DL_I2C_CONTROLLER_START_ENABLE,
		DL_I2C_CONTROLLER_STOP_ENABLE,
		DL_I2C_CONTROLLER_ACK_ENABLE);

	timeout = 500000;
	while ((sent < total) && (timeout--))
	{
		written = DL_I2C_fillControllerTXFIFO(OLED_I2C_INST, &tx_buf[sent], total - sent);
		if (written == 0U)
		{
			continue;
		}
		sent += written;
	}

	if (sent < total)
	{
		DL_I2C_resetControllerTransfer(OLED_I2C_INST);
		return 0U;
	}

	timeout = 500000;
	while ((timeout--) && (DL_I2C_getControllerStatus(OLED_I2C_INST) &
		DL_I2C_CONTROLLER_STATUS_BUSY_BUS))
	{
	}

	if (DL_I2C_getControllerStatus(OLED_I2C_INST) &
		DL_I2C_CONTROLLER_STATUS_ERROR)
	{
		DL_I2C_resetControllerTransfer(OLED_I2C_INST);
		return 0U;
	}

	return 1U;
}

static void OLED_I2C_WriteBuffer(u8 control, u8 *buffer, u16 length)
{
	if (OLED_I2C_WriteBufferOnce(OLED_I2C_ADDR, control, buffer, length))
	{
		return;
	}

	(void)OLED_I2C_WriteBufferOnce(OLED_I2C_ADDR_ALT, control, buffer, length);
}

//反显函数
void OLED_ColorTurn(u8 i)
{
	if(i==0)
		{
			OLED_WR_Byte(0xA6,OLED_CMD);//正常显示
		}
	if(i==1)
		{
			OLED_WR_Byte(0xA7,OLED_CMD);//反色显示
		}
}

//屏幕旋转180度
void OLED_DisplayTurn(u8 i)
{
	if(i==0)
		{
			OLED_WR_Byte(0xC8,OLED_CMD);//正常显示
			OLED_WR_Byte(0xA1,OLED_CMD);
		}
	if(i==1)
		{
			OLED_WR_Byte(0xC0,OLED_CMD);//反转显示
			OLED_WR_Byte(0xA0,OLED_CMD);
		}
}

//发送一个字节
//mode:数据/命令标志 0,表示命令;1,表示数据;
void OLED_WR_Byte(u8 dat,u8 mode)
{
	OLED_I2C_WriteBuffer(mode ? 0x40U : 0x00U, &dat, 1);
}

//开启OLED显示 
void OLED_DisPlay_On(void)
{
	OLED_WR_Byte(0x8D,OLED_CMD);//电荷泵使能
	OLED_WR_Byte(0x14,OLED_CMD);//开启电荷泵
	OLED_WR_Byte(0xAF,OLED_CMD);//点亮屏幕
}

//关闭OLED显示 
void OLED_DisPlay_Off(void)
{
	OLED_WR_Byte(0x8D,OLED_CMD);//电荷泵使能
	OLED_WR_Byte(0x10,OLED_CMD);//关闭电荷泵
	OLED_WR_Byte(0xAE,OLED_CMD);//关闭屏幕
}

//更新显存到OLED	
void OLED_Refresh(void)
{
	u8 i,n;
	u8 page_buf[128];

	for(i=0;i<8;i++)
	{
		OLED_WR_Byte(0xb0+i,OLED_CMD); //设置行起始地址
		OLED_WR_Byte(0x00,OLED_CMD);   //设置低列起始地址
		OLED_WR_Byte(0x10,OLED_CMD);   //设置高列起始地址

		for(n=0;n<128;n++)
		{
			page_buf[n] = OLED_GRAM[n][i];
		}

		OLED_I2C_WriteBuffer(0x40U, page_buf, 128);
  }
}
//清屏函数
void OLED_Clear(void)
{
	u8 i,n;
	for(i=0;i<8;i++)
	{
	   for(n=0;n<128;n++)
			{
			 OLED_GRAM[n][i]=0;//清除所有数据
			}
  }
	OLED_Refresh();//更新显示
}

//画点 
//x:0~127
//y:0~63
//t:1 填充 0,清空	
void OLED_DrawPoint(u8 x,u8 y,u8 t)
{
	u8 i,m,n;
	i=y/8;
	m=y%8;
	n=1<<m;
	if(t){OLED_GRAM[x][i]|=n;}
	else
	{
		OLED_GRAM[x][i]=~OLED_GRAM[x][i];
		OLED_GRAM[x][i]|=n;
		OLED_GRAM[x][i]=~OLED_GRAM[x][i];
	}
}

void OLED_ClearPoint(u8 x,u8 y)
{
	OLED_DrawPoint(x, y, 0);
}

void OLED_ShowChar6x8(u8 x,u8 y,u8 chr,u8 mode)
{
	OLED_ShowChar(x, y, chr, 8, mode);
}

//画线
//x1,y1:起点坐标
//x2,y2:结束坐标
void OLED_DrawLine(u8 x1,u8 y1,u8 x2,u8 y2,u8 mode)
{
	u16 t; 
	int xerr=0,yerr=0,delta_x,delta_y,distance;
	int incx,incy,uRow,uCol;
	delta_x=x2-x1; //计算坐标增量 
	delta_y=y2-y1;
	uRow=x1;//画线起点坐标
	uCol=y1;
	if(delta_x>0)incx=1; //设置单步方向 
	else if (delta_x==0)incx=0;//垂直线 
	else {incx=-1;delta_x=-delta_x;}
	if(delta_y>0)incy=1;
	else if (delta_y==0)incy=0;//水平线 
	else {incy=-1;delta_y=-delta_x;}
	if(delta_x>delta_y)distance=delta_x; //选取基本增量坐标轴 
	else distance=delta_y;
	for(t=0;t<distance+1;t++)
	{
		OLED_DrawPoint(uRow,uCol,mode);//画点
		xerr+=delta_x;
		yerr+=delta_y;
		if(xerr>distance)
		{
			xerr-=distance;
			uRow+=incx;
		}
		if(yerr>distance)
		{
			yerr-=distance;
			uCol+=incy;
		}
	}
}
//x,y:圆心坐标
//r:圆的半径
void OLED_DrawCircle(u8 x,u8 y,u8 r)
{
	int a, b,num;
    a = 0;
    b = r;
    while(2 * b * b >= r * r)      
    {
        OLED_DrawPoint(x + a, y - b,1);
        OLED_DrawPoint(x - a, y - b,1);
        OLED_DrawPoint(x - a, y + b,1);
        OLED_DrawPoint(x + a, y + b,1);
 
        OLED_DrawPoint(x + b, y + a,1);
        OLED_DrawPoint(x + b, y - a,1);
        OLED_DrawPoint(x - b, y - a,1);
        OLED_DrawPoint(x - b, y + a,1);
        
        a++;
        num = (a * a + b * b) - r*r;//计算画的点离圆心的距离
        if(num > 0)
        {
            b--;
            a--;
        }
    }
}



//在指定位置显示一个字符,包括部分字符
//x:0~127
//y:0~63
//size1:选择字体 6x8/6x12/8x16/12x24
//mode:0,反色显示;1,正常显示
void OLED_ShowChar(u8 x,u8 y,u8 chr,u8 size1,u8 mode)
{
	u8 i,m,temp,size2,chr1;
	u8 x0=x,y0=y;
	if(size1==8)size2=6;
	else size2=(size1/8+((size1%8)?1:0))*(size1/2);  //得到字体一个字符对应点阵集所占的字节数
	chr1=chr-' ';  //计算偏移后的值
	for(i=0;i<size2;i++)
	{
		if(size1==8)
			  {temp=asc2_0806[chr1][i];} //调用0806字体
		else if(size1==12)
        {temp=asc2_1206[chr1][i];} //调用1206字体
		else if(size1==16)
        {temp=asc2_1608[chr1][i];} //调用1608字体
		else if(size1==24)
        {temp=asc2_2412[chr1][i];} //调用2412字体
		else return;
		for(m=0;m<8;m++)
		{
			if(temp&0x01)OLED_DrawPoint(x,y,mode);
			else OLED_DrawPoint(x,y,!mode);
			temp>>=1;
			y++;
		}
		x++;
		if((size1!=8)&&((x-x0)==size1/2))
		{x=x0;y0=y0+8;}
		y=y0;
  }
}


//显示字符串
//x,y:起点坐标  
//size1:字体大小 
//*chr:字符串起始地址 
//mode:0,反色显示;1,正常显示
void OLED_ShowString(u8 x,u8 y,u8 *chr,u8 size1,u8 mode)
{
	while((*chr>=' ')&&(*chr<='~'))//判断是不是非法字符!
	{
		OLED_ShowChar(x,y,*chr,size1,mode);
		if(size1==8)x+=6;
		else x+=size1/2;
		chr++;
  }
}

//m^n
u32 OLED_Pow(u8 m,u8 n)
{
	u32 result=1;
	while(n--)
	{
	  result*=m;
	}
	return result;
}

//显示数字
//x,y :起点坐标
//num :要显示的数字
//len :数字的位数
//size:字体大小
//mode:0,反色显示;1,正常显示
void OLED_ShowNum(u8 x,u8 y,u32 num,u8 len,u8 size1,u8 mode)
{
	u8 t,temp,m=0;
	if(size1==8)m=2;
	for(t=0;t<len;t++)
	{
		temp=(num/OLED_Pow(10,len-t-1))%10;
			if(temp==0)
			{
				OLED_ShowChar(x+(size1/2+m)*t,y,'0',size1,mode);
      }
			else 
			{
			  OLED_ShowChar(x+(size1/2+m)*t,y,temp+'0',size1,mode);
			}
  }
}

//显示汉字
//x,y:起点坐标
//num:汉字对应的序号
//mode:0,反色显示;1,正常显示
void OLED_ShowChinese(u8 x,u8 y,u8 num,u8 size1,u8 mode)
{
	u8 m,temp;
	u8 x0=x,y0=y;
	u16 i,size3=(size1/8+((size1%8)?1:0))*size1;  //得到字体一个字符对应点阵集所占的字节数
	for(i=0;i<size3;i++)
	{
		if(size1==16)
				{temp=Hzk1[num][i];}//调用16*16字体
		else if(size1==24)
				{temp=Hzk2[num][i];}//调用24*24字体
		else if(size1==32)       
				{temp=Hzk3[num][i];}//调用32*32字体
		else if(size1==64)
				{temp=Hzk4[num][i];}//调用64*64字体
		else return;
		for(m=0;m<8;m++)
		{
			if(temp&0x01)OLED_DrawPoint(x,y,mode);
			else OLED_DrawPoint(x,y,!mode);
			temp>>=1;
			y++;
		}
		x++;
		if((x-x0)==size1)
		{x=x0;y0=y0+8;}
		y=y0;
	}
}

//num 显示汉字的个数
//space 每一遍显示的间隔
//mode:0,反色显示;1,正常显示
void OLED_ScrollDisplay(u8 num,u8 space,u8 mode)
{
	u8 i,n,t=0,m=0,r;
	while(1)
	{
		if(m==0)
		{
	    OLED_ShowChinese(128,24,t,16,mode); //写入一个汉字保存在OLED_GRAM[][]数组中
			t++;
		}
		if(t==num)
			{
				for(r=0;r<16*space;r++)      //显示间隔
				 {
					for(i=1;i<144;i++)
						{
							for(n=0;n<8;n++)
							{
								OLED_GRAM[i-1][n]=OLED_GRAM[i][n];
							}
						}
           OLED_Refresh();
				 }
        t=0;
      }
		m++;
		if(m==16){m=0;}
		for(i=1;i<144;i++)   //实现左移
		{
			for(n=0;n<8;n++)
			{
				OLED_GRAM[i-1][n]=OLED_GRAM[i][n];
			}
		}
		OLED_Refresh();
	}
}

//x,y：起点坐标
//sizex,sizey,图片长宽
//BMP[]：要写入的图片数组
//mode:0,反色显示;1,正常显示
void OLED_ShowPicture(u8 x,u8 y,u8 sizex,u8 sizey,u8 BMP[],u8 mode)
{
	u16 j=0;
	u8 i,n,temp,m;
	u8 x0=x,y0=y;
	sizey=sizey/8+((sizey%8)?1:0);
	for(n=0;n<sizey;n++)
	{
		 for(i=0;i<sizex;i++)
		 {
				temp=BMP[j];
				j++;
				for(m=0;m<8;m++)
				{
					if(temp&0x01)OLED_DrawPoint(x,y,mode);
					else OLED_DrawPoint(x,y,!mode);
					temp>>=1;
					y++;
				}
				x++;
				if((x-x0)==sizex)
				{
					x=x0;
					y0=y0+8;
				}
				y=y0;
     }
	 }
}
//OLED的初始化
void OLED_Init(void)
{
	delay_ms(100);
    OLED_WR_Byte(0xAE,OLED_CMD); // display off
    OLED_WR_Byte(0xD5,OLED_CMD); // clock divide
    OLED_WR_Byte(0x80,OLED_CMD);
    OLED_WR_Byte(0xA8,OLED_CMD); // multiplex ratio
    OLED_WR_Byte(0x3F,OLED_CMD);
    OLED_WR_Byte(0xD3,OLED_CMD); // display offset
    OLED_WR_Byte(0x00,OLED_CMD);
    OLED_WR_Byte(0x40,OLED_CMD); // start line
    OLED_WR_Byte(0x20,OLED_CMD); // page addressing mode
    OLED_WR_Byte(0x02,OLED_CMD);
    OLED_WR_Byte(0xA1,OLED_CMD); // segment remap
    OLED_WR_Byte(0xC8,OLED_CMD); // COM scan direction
    OLED_WR_Byte(0xDA,OLED_CMD); // COM pins
    OLED_WR_Byte(0x12,OLED_CMD);
    OLED_WR_Byte(0x81,OLED_CMD); // contrast
    OLED_WR_Byte(0x7F,OLED_CMD);
    OLED_WR_Byte(0xD9,OLED_CMD); // pre-charge
    OLED_WR_Byte(0xF1,OLED_CMD);
    OLED_WR_Byte(0xDB,OLED_CMD); // vcomh
    OLED_WR_Byte(0x40,OLED_CMD);
    OLED_WR_Byte(0x8D,OLED_CMD); // charge pump
    OLED_WR_Byte(0x14,OLED_CMD);
    OLED_WR_Byte(0xA4,OLED_CMD); // resume RAM display
    OLED_WR_Byte(0xA6,OLED_CMD); // normal display
  //  OLED_Clear();
    OLED_WR_Byte(0xAF,OLED_CMD); // display on
}

