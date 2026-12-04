/* UNIT_STATUS: Matching */
#include "game/battle/b_get_mot_mat.h"
#include "game/memory.h"

extern bGetMotMatEntry lbl_80309E14;
extern u8 lbl_80309EC8[];
extern void *bFindModelNodeByPreorderIndex(void *, s32);
extern void debugPrintf(const char *, ...);
extern void njSetMatrix(void *, void *);
extern void njInvertMatrix(void *);
extern void fn_80291C44(void *);
extern void njMultiMatrix(void *, void *);
extern void fn_802938C0(void (*)(void *));

/* [V] The only owned literals and state, including trailing pool padding. */
#pragma pool_data on
const char bGetMotMatDeleteErrorMessage[0x24] = "Error > bDelGetMotMat() > Can't Del";
const char bGetMotMatAddErrorMessage[0x15] = "Error: bAddGetMotMat";
void *bGetMotMatScratchMatrices[2];

void bCaptureMotMatForNode(void *objectNode)
{
    bGetMotMatEntry *entry = lbl_80309E14.next;
    while (entry != 0) {
        if (objectNode == entry->modelNode) {
            switch (entry->captureMode) {
            case 0:
                njSetMatrix(entry->outputMatrix, lbl_80309EC8);
                njInvertMatrix(entry->outputMatrix);
                fn_80291C44(bGetMotMatScratchMatrices[0]);
                njMultiMatrix(entry->outputMatrix, bGetMotMatScratchMatrices[0]);
                break;
            case 1:
                fn_80291C44(entry->outputMatrix);
                break;
            }
        }
        entry = entry->next;
    }
}

void bToggleGetMotMatCapture(void *outputMatrix)
{
    bGetMotMatEntry *entry;
    bGetMotMatEntry *link = &lbl_80309E14;
    while ((entry = link->next) != 0) {
        if (entry->outputMatrix == outputMatrix) {
            entry->captureMode ^= 0x80;
        }
        if (link->next == 0) {
            break;
        }
        link = link->next;
    }
}

void bDelGetMotMatByNodeIndex(void *outputMatrix, void *modelRoot, s32 nodeIndex)
{
    void *modelNode = bFindModelNodeByPreorderIndex(modelRoot, nodeIndex);
    bDelGetMotMat(outputMatrix, modelNode);
}

/* [V] Keep the wrapper's call rather than inlining the removal traversal. */
#pragma dont_inline on
void bDelGetMotMat(void *outputMatrix, void *modelNode)
{
    bGetMotMatEntry *link = &lbl_80309E14;
    bGetMotMatEntry *entry;
    if (link->next == 0) {
        debugPrintf(bGetMotMatDeleteErrorMessage);
    }
    while ((entry = link->next) != 0) {
        if (entry->outputMatrix == outputMatrix && entry->modelNode == modelNode) {
            link->next = entry->next;
            memFree(entry);
        }
        /* [V] This advance also happens after deleting an entry. */
        if (link->next == 0) {
            break;
        }
        link = link->next;
    }
}
#pragma dont_inline reset

s32 bAddGetMotMat(void *outputMatrix, void *modelRoot, s32 nodeIndex, u8 captureMode)
{
    void *modelNode = bFindModelNodeByPreorderIndex(modelRoot, nodeIndex);
    bGetMotMatEntry *link = &lbl_80309E14;
    bGetMotMatEntry *entry;
    if (outputMatrix == 0 || modelNode == 0) {
        debugPrintf(bGetMotMatAddErrorMessage);
    }
    entry = fn_801E1A74(1, 0x10);
    if (entry == 0) {
        debugPrintf(bGetMotMatAddErrorMessage);
    }
    /* [V] Diagnostics return; the reference does not guard these stores. */
    entry->outputMatrix = outputMatrix;
    entry->modelNode = modelNode;
    entry->captureMode = captureMode;
    entry->next = link->next;
    link->next = entry;
    return 1;
}

void bInitGetMotMat(void)
{
    bGetMotMatEntry *entry;
    bGetMotMatEntry *next;
    /* [V] The reference clears the head before loading it for the free loop. */
    lbl_80309E14.next = 0;
    entry = lbl_80309E14.next;
    while (entry != 0) {
        next = entry->next;
        memFree(entry);
        entry = next;
    }
    fn_802938C0(bCaptureMotMatForNode);
    bGetMotMatScratchMatrices[0] = fn_801E1C7C(0x40);
}
