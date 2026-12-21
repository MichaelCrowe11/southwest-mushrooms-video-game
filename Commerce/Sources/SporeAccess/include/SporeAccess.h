#ifndef SPORE_ACCESS_H
#define SPORE_ACCESS_H
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

// A preview policy only. The game must keep its ordinary access when enforce is false.
typedef struct {
    bool enforce;
    bool firstChapter;
    bool premium;
    bool sunsetScarf;
    bool expansion;
} SRAccess;

typedef struct {
    bool premium;
    bool scarf;
    bool expansion;
} SROwnership;

// Only include verified, current non-consumables in a fresh snapshot.
// The caller is responsible for StoreKit signature and environment checks.
void SRInclude(SROwnership *snapshot, const char *productID, bool verified, bool revoked);
SRAccess SREvaluate(bool previewEnabled, SROwnership snapshot);

#ifdef __cplusplus
}
#endif
#endif
