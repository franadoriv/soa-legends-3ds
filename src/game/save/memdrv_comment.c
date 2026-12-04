#include "game/save/memdrv_comment.h"
extern const char *lbl_802B9428[];
extern const char lbl_8034B690[8];
extern u32 strlen(const char *);
extern s32 sprintf(char *,const char *,...);

/* NON_MATCHING: memdrvFormatSaveComment - pass 1: two bounded-copy forms tried; commentCursor and commentCapacity scheduling remain different. */
void memdrvFormatSaveComment(s32 slotNumber,s32 locationId,char *comment,s32 commentCapacity)
{
    const char *locationName=lbl_802B9428[locationId];
    s32 nameLength=(s32)strlen(locationName);
    s32 availableNameBytes=(s32)((u32)commentCapacity-4U);
    s32 copyLimit;
    s32 commentOffset;
    char *commentCursor;
    if (nameLength<availableNameBytes) { sprintf(comment,lbl_8034B690,slotNumber,locationName); return; }
    copyLimit=(s32)((u32)availableNameBytes-1U);
    comment[0]=0x23; comment[1]=(char)((u32)slotNumber+0x30U); comment[2]=0x20;
    commentCursor=comment+3;
    for (commentOffset=3;commentOffset<copyLimit;++commentOffset) {
        u8 character=(u8)*locationName;
        if ((s8)character==0) break;
        *commentCursor=character; ++locationName; ++commentCursor;
    }
    *commentCursor=0;
}
