#include <reg52.h>

/*
 * 8 位数码管动态扫描，显示 0~7
 *
 * 段选：P0 → 74HC245 → a~g、dp（共阴：对应 bit 写 1 点亮）
 * 位选：P2.2 / P2.3 / P2.4 → 74HC138，一次只点亮其中一位
 *
 * bit:  0 1 2 3 4 5 6 7
 * 段:   a b c d e f g dp
 */

/* 接到 74HC138 的 A/B/C，用来选中第几位数码管 */
sbit LSA = P2 ^ 2; /* 138-A，位选最低位 */
sbit LSB = P2 ^ 3; /* 138-B */
sbit LSC = P2 ^ 4; /* 138-C，位选最高位 */

/*
 * 段码表：下标是数字，值是要送给 P0 的电平
 * 例如 SegCode[0]=0x3F → 显示字形 "0"
 */
unsigned char code SegCode[] = {
    0x3F, /* 0: a b c d e f   */
    0x06, /* 1:   b c         */
    0x5B, /* 2: a b   d e   g */
    0x4F, /* 3: a b c d     g */
    0x66, /* 4:   b c     f g */
    0x6D, /* 5: a   c d   f g */
    0x7D, /* 6: a   c d e f g */
    0x07, /* 7: a b c         */
    0x7F  /* 8: a b c d e f g */
};

/*
 * 显示缓冲：DispBuf[i] = 第 i 位要显示的数字
 * 本板位选 i=0 在最右边，所以写成倒序：
 *   左 → 右 看到的是 0 1 2 3 4 5 6 7
 */
unsigned char code DispBuf[8] = {7, 6, 5, 4, 3, 2, 1, 0};

/* 软件延时，大约 ms 毫秒（按 12MHz 晶振估算） */
void Delay1ms(unsigned int ms) {
  unsigned int i, j;
  for (i = ms; i > 0; i--)
    for (j = 110; j > 0; j--)
      ;
}

/* 选中第 pos 位（0~7），把 pos 的二进制送到 138 的 ABC */
void SelectDigit(unsigned char pos) {
  LSA = pos & 0x01;        /* bit0 → A */
  LSB = (pos >> 1) & 0x01; /* bit1 → B */
  LSC = (pos >> 2) & 0x01; /* bit2 → C */
}

/*
 * 动态扫描一整轮：
 * 每次只亮一位 → 延时 → 熄灭再切下一位
 * 扫得快，人眼就觉得 8 位同时在显示
 */
void DigDisplay(void) {
  unsigned char i;

  for (i = 0; i < 8; i++) {
    SelectDigit(i);           /* 1. 选中第 i 位 */
    P0 = SegCode[DispBuf[i]]; /* 2. 送这一位的段码 */
    Delay1ms(2);              /* 3. 保持亮一小会儿 */
    P0 = 0x00;                /* 4. 清段，防止切位时鬼影 */
  }
}

void main(void) {
  P0 = 0x00; /* 段选先全灭 */
  P2 = 0x00; /* 位选先清零 */

  while (1) {
    DigDisplay(); /* 反复扫描，画面保持 0~7 */
  }
}
