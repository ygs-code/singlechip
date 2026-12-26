#include <reg52.h>

/*
 * ========== 先搞懂：为啥一直扫描，数字还能变？ ==========
 *
 * 数码管 8 位是「共用段线」的，同一时刻只能亮 1 位。
 * 所以必须飞快地轮流点：第0位→第1位→…→第7位→再回到第0位……
 * 这叫「动态扫描」。扫得够快，人眼就觉得 8 位同时亮。
 *
 * 扫描时读的是 DispBuf[]：
 *   DigDisplay() 只负责「按 DispBuf 把各位画出来」
 *   它不管几点，只认缓冲里现在存的是几。
 *
 * 数字怎么变？
 *   Timer0 中断在后台计时：每过 1 秒 sec++，并置 time_update=1
 *   主循环发现标志后，调用 UpdateDispBuf() 改 DispBuf 的内容
 *   下一次扫描就会按新内容显示 → 你就看到秒在跳
 *
 * 比喻：
 *   DigDisplay  = 投影仪不停刷新画面（必须一直转）
 *   DispBuf     = 胶片/幻灯片内容
 *   UpdateDispBuf = 换一张新幻灯片（只有时间变了才换）
 *
 * 显示格式（左→右）：时十 时个 - 分十 分个 - 秒十 秒个
 * 本板位选 i=0 在最右边，所以 DispBuf[0] = 秒的个位
 *
 * 段选 P0；位选 P2.2/P2.3/P2.4 → 74HC138
 * bit: 0 1 2 3 4 5 6 7
 * 段:  a b c d e f g dp
 */

/* ---------- 位选脚：告诉 138「现在点亮第几位」 ---------- */
sbit LSA = P2 ^ 2; /* 138 的 A */
sbit LSB = P2 ^ 3; /* 138 的 B */
sbit LSC = P2 ^ 4; /* 138 的 C */

/*
 * 段码表：数字 → P0 要输出的电平
 * 下标 0~9 是数字；下标 10 是分隔符 '-'（只亮 g 段）
 */
unsigned char code SegCode[] = {
    0x3F, /* 0 */
    0x06, /* 1 */
    0x5B, /* 2 */
    0x4F, /* 3 */
    0x66, /* 4 */
    0x6D, /* 5 */
    0x7D, /* 6 */
    0x07, /* 7 */
    0x7F, /* 8 */
    0x6F, /* 9 */
    0x40  /* 10: '-' */
};

/*
 * 显示缓冲（放在 RAM，可随时改）
 * DigDisplay 每一轮扫描都读它；
 * UpdateDispBuf 改它之后，画面内容就变了。
 */
unsigned char DispBuf[8];

/* 当前时间；改这三个数 = 改开机显示的初始时间 */
unsigned char hour = 18;
unsigned char min = 13;
unsigned char sec = 20;

unsigned int ms_cnt = 0; /* 中断里累加的毫秒数，到 1000 算 1 秒 */
bit time_update = 1;     /* 1=需要把时间重新写入 DispBuf；上电先刷一次 */

/* ---------- 定时器：在「后台」走时，不占用扫描 ---------- */
/* 12MHz 晶振：机器周期 1us，装初值 65536-1000 → 约每 1ms 中断一次 */
void Timer0Init(void) {
  TMOD &= 0xF0;
  TMOD |= 0x01; /* 定时器0，16 位模式 */
  TH0 = 0xFC;   /* 初值高字节 */
  TL0 = 0x18;   /* 初值低字节 */
  ET0 = 1;      /* 允许定时器0中断 */
  EA = 1;       /* 开总中断 */
  TR0 = 1;      /* 启动定时器 */
}

/*
 * 中断服务：大约每 1ms 进来一次
 * 注意：这里只改 hour/min/sec 和标志，不要在这里扫数码管
 * （中断要短；扫描交给主循环慢慢做）
 */
void Timer0_ISR(void) interrupt 1 {
  TH0 = 0xFC; /* 重装初值，否则下一拍不准 */
  TL0 = 0x18;

  ms_cnt++;
  if (ms_cnt >= 1000) { /* 满 1000ms → 过了 1 秒 */
    ms_cnt = 0;
    sec++;
    if (sec >= 60) {
      sec = 0;
      min++;
      if (min >= 60) {
        min = 0;
        hour++;
        if (hour >= 24)
          hour = 0;
      }
    }
    time_update = 1; /* 告诉主循环：DispBuf 该换新数字了 */
  }
}

/*
 * 把 hour/min/sec 「翻译」成 8 位要显示的内容，写入 DispBuf
 * 只有时间变了才调用；扫描函数只读 DispBuf，不直接读 hour
 */
void UpdateDispBuf(void) {
  // 这个相当于 更新显示 内容指针是吧
  DispBuf[7] = hour / 10; /* 最左：时的十位 */

  DispBuf[6] = hour % 10; /* 时的个位 */
  DispBuf[5] = 10;        /* '-' */
  DispBuf[4] = min / 10;
  DispBuf[3] = min % 10;
  DispBuf[2] = 10; /* '-' */
  DispBuf[1] = sec / 10;
  DispBuf[0] = sec % 10; /* 最右：秒的个位 */
}

/* 粗延时，给每一位亮一小会儿用（约 ms 毫秒） */
void Delay1ms(unsigned int ms) {
  unsigned int i, j;
  for (i = ms; i > 0; i--)
    for (j = 110; j > 0; j--)
      ;
}

/* 选中第 pos 位（0~7）：把 pos 的二进制送到 138 的 A/B/C */
void SelectDigit(unsigned char pos) {
  LSA = pos & 0x01;
  LSB = (pos >> 1) & 0x01;
  LSC = (pos >> 2) & 0x01;
}

/*
 * 扫一轮 8 位 = 「画一帧」
 * 关键：永远是 SegCode[ DispBuf[i] ]
 * 所以：
 *   - DispBuf 不变 → 一直显示同一个时间
 *   - DispBuf 被 UpdateDispBuf 改过 → 下一轮扫描数字就变了
 * 必须反复调用，停扫画面就灭/只剩一位闪

 */
void DigDisplay(void) {
  unsigned char i;

  for (i = 0; i < 8; i++) {
    SelectDigit(i);           /* 点亮第 i 位 */
    P0 = SegCode[DispBuf[i]]; /* 按缓冲里的数字送段码 */
    Delay1ms(2);              /* 亮一会儿 */
    P0 = 0x00;                /* 熄灭再切下一位，防鬼影 */
  }
}

void main(void) {
  P0 = 0x00;
  P2 = 0x00;

  Timer0Init();    /* 后台开始计时 */
  UpdateDispBuf(); /* 先把初始时间写进 DispBuf */

  while (1) {
    /* 时间变了？换「幻灯片」内容 */
    if (time_update) {
      time_update = 0;
      UpdateDispBuf(); /* 只改 DispBuf，不直接操作数码管 */
    }
    /* 不管时间变不变，都要一直扫描，画面才维持住 */
    DigDisplay();
  }
}
