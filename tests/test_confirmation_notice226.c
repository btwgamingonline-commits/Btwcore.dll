#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/auction/notice226.h"
#define NOTICE(s) ba226Notice(s,strlen(s))
int main(void)
{
    assert(NOTICE("[Boosty] Коробка Gift №1 открыта.")==4);
    assert(NOTICE("[Boosty] Коробка Gift №0 открыта.")==0);
    assert(NOTICE("[Boosty] Коробка Gift №1 ожидает открытия.")==0);
    assert(NOTICE("[Boosty] Коробка Gift №1 открыта. Лишний текст")==0);
    assert(NOTICE("[Boosty] Получено коробок Gift: 1.")==0);
    assert(NOTICE("[Аукцион] Аукцион: покупка лота №7 завершена. Предмет выдан в инвентарь.")==1);
    assert(NOTICE("[Аукцион] Аукцион: лот №7 продан. Оплата зачислена в инвентарь.")==2);
    puts("PASS exact committed purchase/sale/gift sound notices");
    return 0;
}
