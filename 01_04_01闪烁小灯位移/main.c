#include <reg52.h>
#include <intrins.h>   /* _nop_() 声明在这里 */

/*
 * 一排小灯位移（P2.0 ~ P2.7）
 * 共阳：0 亮，1 灭
 * 晶振：11.0592MHz
 *
 * led: 0000 0001 → 0000 0010 → … → 1000 0000
 * P2 = ~led 后：一盏灯从右往左跑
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

	led = 0x80;   /* 0000 0001：从最右边 P2.0 开始 */

	while (1)
	{
		P2 = ~led;      /* 先输出：该位取反后为 0，灯亮 */
		Delay100ms();   /* 再延时 */
		led >>= 1;      /* 最后左移 */

		if (led == 0)   /* 1 已经移出，变成 0000 0000 */
			led = 0x80; /* 从头再来 */
	}
}
