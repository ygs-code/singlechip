#include <reg52.h>
#include <intrins.h>   /* _nop_() 声明在这里 */

/*
 * 流水灯逐渐点亮（P2.0 ~ P2.7）
 * 共阳：0 亮，1 灭
 * 晶振：11.0592MHz
 *
 * 0000 0000 → 0000 0001 → 0000 0011 → … → 0111 1111
   
 */

void Delay100ms(void)	//@11.0592MHz
{
	unsigned char data i, j, k;

	_nop_();
	_nop_();
	i = 5;
	j = 52;
	k = 195;
	do
	{
		do
		{
			while (--k);
		} while (--j);
	} while (--i);
}


void main(void)
{
	unsigned char val = 0x00;

	while (1)
	{
		P2 = val;       /* 直接输出 */
		Delay100ms();

		if (val == 0x7F)
		{
			val = 0x00;
		}
		else
		{
			/* 左移一位再低位补 1：00000001 → 00000011 → … */
			val = (val << 1) | 0x01;
		}
	}
}
