#include <reg52.h>

/*
 * 只用 P2.0 控一盏灯
 * 共阳：0 亮，1 灭
 */

sbit LED1 = P2^0;   /* P2.0 */

void DelayMs(unsigned int ms)
{
	unsigned int i, j;
	for (i = ms; i > 0; i--)
		for (j = 110; j > 0; j--)
			;
}

void main(void)
{
	P2 = 0xFF;   /* 先灭 P2 上的灯 */

	while (1)
	{
		LED1 = 0;    /* P2.0 = 0，亮 */
		DelayMs(500);
		LED1 = 1;    /* P2.0 = 1，灭 */
		DelayMs(500);
	}
}
