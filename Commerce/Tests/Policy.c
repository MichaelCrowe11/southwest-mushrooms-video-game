#include "SporeAccess.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    const char *products[] = {"com.crowelogic.sporerun.premium", "com.crowelogic.sporerun.sunsetscarf", "com.crowelogic.sporerun.embers"};
    for (unsigned mask = 0; mask < 8; ++mask) {
        SROwnership owned = {0};
        SRInclude(&owned, "unknown", true, false);
        SRInclude(&owned, NULL, true, false);
        for (int i=0; i<3; ++i) {
            SRInclude(&owned, products[i], false, false);
            SRInclude(&owned, products[i], true, true);
            if (mask & (1u << i)) {
                SRInclude(&owned, products[i], true, false);
                SRInclude(&owned, products[i], true, false);
            }
        }
        SRAccess off = SREvaluate(false, owned);
        assert(!off.enforce && off.firstChapter && !off.premium && !off.sunsetScarf && !off.expansion);
        SRAccess on = SREvaluate(true, owned);
        assert(on.enforce && on.firstChapter);
        assert(on.premium == !!(mask & 1) && on.sunsetScarf == !!(mask & 2));
        assert(on.expansion == ((mask & 5) == 5));
    }
    puts("All eight ownership combinations passed in disabled and preview modes");
}
