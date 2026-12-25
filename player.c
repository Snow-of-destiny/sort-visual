#include "player.h"

void playerInit(Player* p, int total)
{
    if (p == 0) {
        return;
    }

    p->total = total;
    p->cur = total > 0 ? 0 : -1;
    p->playing = 0;
    p->speed = SPEED_NORMAL;
}

void playerReset(Player* p)
{
    if (p == 0) {
        return;
    }

    p->cur = p->total > 0 ? 0 : -1;
    p->playing = 0;
}

int playerNext(Player* p)
{
    if (p == 0 || p->total <= 0) {
        return 0;
    }

    if (p->cur < p->total - 1) {
        p->cur++;
        return 1;
    }

    return 0;
}

int playerPrev(Player* p)
{
    if (p == 0 || p->total <= 0) {
        return 0;
    }

    if (p->cur > 0) {
        p->cur--;
        return 1;
    }

    return 0;
}

int playerTimerMs(const Player* p)
{
    int speed = p != 0 ? p->speed : SPEED_NORMAL;

    if (speed == SPEED_SLOW) {
        return 800;
    }
    if (speed == SPEED_FAST) {
        return 90;
    }
    return 320;
}

int playerAtEnd(const Player* p)
{
    return (p != 0 && p->total > 0 && p->cur >= p->total - 1) ? 1 : 0;
}

int playerAtStart(const Player* p)
{
    return (p != 0 && p->cur <= 0) ? 1 : 0;
}
