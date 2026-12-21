#include "SporeAccess.h"
#include <string.h>
void SRInclude(SROwnership *p, const char *id, bool verified, bool revoked) {
    if (!p || !id || !verified || revoked) return;
    if (!strcmp(id, "com.crowelogic.sporerun.premium")) p->premium = true;
    if (!strcmp(id, "com.crowelogic.sporerun.sunsetscarf")) p->scarf = true;
    if (!strcmp(id, "com.crowelogic.sporerun.embers")) p->expansion = true;
}
SRAccess SREvaluate(bool previewEnabled, SROwnership p) {
    SRAccess access = {
        .enforce = previewEnabled,
        .firstChapter = true,
        .premium = previewEnabled && p.premium,
        .sunsetScarf = previewEnabled && p.scarf,
        .expansion = previewEnabled && p.premium && p.expansion
    };
    return access;
}
