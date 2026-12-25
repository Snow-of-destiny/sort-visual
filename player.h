#ifndef PLAYER_H
#define PLAYER_H

#define SPEED_SLOW 0
#define SPEED_NORMAL 1
#define SPEED_FAST 2

typedef struct {
    int cur;       /* 当前事件下标，-1 表示尚未载入 */
    int total;     /* 事件总数 */
    int playing;   /* 是否正在自动播放 */
    int speed;     /* SPEED_SLOW / SPEED_NORMAL / SPEED_FAST */
} Player;

void playerInit(Player* p, int total);
void playerReset(Player* p);

/* 前进一步，成功返回 1；已在末尾返回 0 */
int playerNext(Player* p);
/* 后退一步，成功返回 1；已在开头返回 0 */
int playerPrev(Player* p);

int playerTimerMs(const Player* p);
int playerAtEnd(const Player* p);
int playerAtStart(const Player* p);

#endif
