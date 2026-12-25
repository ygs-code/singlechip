#include <reg52.h>
#include <intrins.h>   /* _nop_() 声明在这里 */

/*
 * 一排小灯闪烁（P2.0 ~ P2.7）
 * 共阳接法：写 0 点亮，写 1 熄灭
 * 晶振：11.0592MHz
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
	while (1)
	{
		P2 = 0x00;   /* 0000 0000：P2 口 8 位全 0，一排灯全亮 */
		Delay100ms();
		P2 = 0xFF;   /* 1111 1111：P2 口 8 位全 1，一排灯全灭 */
		Delay100ms();
	}
}
