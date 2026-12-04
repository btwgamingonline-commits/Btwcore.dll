#include <assert.h>
#include <stdio.h>
#include "../source/auction/sync_gate226.h"

int main(void)
{
    BA226Gate g={0};
    assert(ba226Begin(&g,0)==BA226_IGNORE);
    assert(ba226Begin(&g,1)==BA226_APPLY);
    assert(ba226Finish(&g,1,1)==BA226_ACK);
    assert(ba226Begin(&g,1)==BA226_ACK);
    assert(g.attempts==1);
    assert(ba226Begin(&g,2)==BA226_APPLY);
    assert(ba226Begin(&g,1)==BA226_IGNORE);
    assert(ba226Finish(&g,0,1)==BA226_FAIL);
    assert(ba226Begin(&g,2)==BA226_FAIL);
    assert(ba226Begin(&g,3)==BA226_FAIL);
    assert(g.attempts==1);
    ba226Reset(&g);
    for(unsigned i=0;i<4;i++){
        assert(ba226Begin(&g,1)==BA226_APPLY);
        assert(ba226Finish(&g,0,0)==(i==3?BA226_FAIL:BA226_IGNORE));
    }
    assert(ba226Begin(&g,1)==BA226_FAIL);
    ba226Reset(&g);
    assert(ba226Begin(&g,1)==BA226_APPLY);
    assert(ba226Finish(&g,0,0)==BA226_IGNORE);
    assert(ba226Begin(&g,1)==BA226_APPLY);
    assert(ba226Finish(&g,1,0)==BA226_ACK);
    puts("PASS auction reconciliation gate");
    return 0;
}
