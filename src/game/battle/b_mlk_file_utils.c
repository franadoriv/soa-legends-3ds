#include "game/battle/b_mlk_file_utils.h"

/* UNIT_STATUS: Matching */
#include "game/battle/b_action_mlk_load.h"

extern void fn_802AC730(void *, s32, s32);
extern char *strcat(char *, const char *);
extern s32 dvdFileExists(char *);

s32 dvdPathExistsConcat(char *pathPrefix, char *fileName)
{
    char path[0x100];

    fn_802AC730(path, 0, 0xFF);
    strcat(path, pathPrefix);
    strcat(path, fileName);
    return dvdFileExists(path);
}

s32 bIsMlkLoaderIdle(void)
{
    return lbl_8030A10C.loaderTask == 0;
}
