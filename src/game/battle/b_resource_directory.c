#include "game/battle/b_resource_directory.h"

/* UNIT_STATUS: Matching */

extern const char lbl_802B069C[];
__declspec(section ".sdata2") extern const char lbl_803489E8[];

extern u8 bParseResourceFileName(char *, s32 *);
extern s32 sprintf(char *, const char *, ...);

void bGetResourceDirectoryForName(char *directory, char *fileName)
{
    s32 resourceId;

    switch (bParseResourceFileName(fileName, &resourceId)) {
    default:
    case 0:
        sprintf(directory, lbl_802B069C);
        break;
    case 1:
        switch (resourceId / 100000) {
        case 99:
            sprintf(directory, lbl_802B069C);
            break;
        default:
            sprintf(directory, lbl_803489E8);
            break;
        }
        break;
    case 2:
    case 3:
        sprintf(directory, lbl_803489E8);
        break;
    }
}
