#include <reg52.h>
#include <intrins.h>   /* _nop_() 声明在这里 */

/*
 * 流水灯逐渐点亮（P2.0 ~ P2.7）
 * 共阳：0 亮，1 灭
 * 晶振：11.0592MHz
 *
 * 1111 1110 → 1111 1100 → 1111 1000 → … → 0000 0000
 * 从右边开始，亮的灯越来越多，最后全亮，再从头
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
	unsigned char led;

	led = 0xFE;   /* 1111 1110：先亮最右边一盏 */

	while (1)
	{
		P2 = led;       /* 直接输出，不用取反 */
		Delay100ms();

		if (led == 0x00)   /* 已经到全 0（全亮） */
			led = 0xFE;    /* 回到 1111 1110 */
		else
			led <<= 1;     /* 左移：11111110 → 11111100 → 11111000 → … */
	}
}
