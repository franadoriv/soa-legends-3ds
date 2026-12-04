#include "game/field/fld_battle_results.h"
#include "game/system/game_state.h"

#pragma dont_inline on

extern s32 lbl_803475D8, lbl_80346DD4;
extern fldResultsSummaryView lbl_803082F8;
extern struct { u32 unk0,unk4,unk8; } *lbl_80311A60[];
extern struct { char name[0x11]; s8 elementIndex; u8 unk12[0x1E]; } lbl_802C4BF0[];
extern struct { u8 unk0[0x12]; s8 unk12; u8 unk13[0x11]; } lbl_802D7E4C[];
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
extern void *memset(void *,s32,u32);
extern char *strcpy(char *,const char *), *strcat(char *,const char *);
extern void spriteImageArchiveLoadFile(worldMapImageArchiveView *,const char *), spriteImageArchiveReleaseBuffers(worldMapImageArchiveView *);
extern worldMapSpriteImageView *spriteImageArchiveGetImage(worldMapImageArchiveView *,s32);
extern void menuAnimSetMoveTarget(fldResultsMotionTrack *,u16,s32,f32,f32);
extern void animSetStateAndDelay(fldResultsMotionTrack *,u16,u16);
extern void animationFinishImmediately(fldResultsMotionTrack *), animationUpdate(fldResultsMotionTrack *);
extern s32 menuAnimIsActive(fldResultsMotionTrack *);
extern void spriteDrawImageQuadsWithStateDefaultTexture(worldMapSpriteImageView *,s32,s32,s32,f32,f32,f32,f32);
extern f32 textGetPriority(void);
extern void textSetPriority(f32),textPushColor(void),textSetColor(u32),textPopColor(s32);
extern void textQueueString(s32,s32,const char *),textQueueDecimalNumber(s32,s32,s32,u32);
extern s16 itemGetCategory(s16);
extern const char *itemGetName(s16);
extern void sndStopMusicIfBank(s32),sndStopHandle(u32);
extern u32 sndQueueMusicSequence(s32,s32,s32),sndPlaySequence(s32,s32,s8);

typedef struct fldResultsItemIconTable { s32 imageIds[18]; } fldResultsItemIconTable;
typedef struct fldResultsElementIconTable { s32 imageIds[6]; } fldResultsElementIconTable;
typedef struct fldResultsPoint16 { s16 x,y; } fldResultsPoint16;
typedef struct fldResultsStatGainLayout { fldResultsPoint16 positions[4]; } fldResultsStatGainLayout;
typedef struct fldResultsSkillExperienceLayout { struct { s32 x,y; } positions[6]; } fldResultsSkillExperienceLayout;
typedef struct fldResultsLayerDepthTable { f32 depths[22]; } fldResultsLayerDepthTable;
typedef struct fldResultsDigitTable { const char *strings[10]; } fldResultsDigitTable;
const fldResultsItemIconTable fldResultsItemIconIds={{30,45,31,30,48,49,54,53,39,40,41,42,43,44,49,50,51,52}};
const fldResultsStatGainLayout fldResultsStatGainPositions={{{416,94},{548,94},{416,118},{548,118}}};
const fldResultsSkillExperienceLayout fldResultsSkillExperiencePositions={{{381,94},{477,94},{573,94},{381,118},{477,118},{573,118}}};
const fldResultsElementIconTable fldResultsAbilityElementIconIds={{32,33,35,34,36,37}};
__declspec(section ".sdata2") const char fldResultsDigitZero[]="\x82\x4F";
__declspec(section ".sdata2") const char fldResultsDigitOne[]="\x82\x50";
__declspec(section ".sdata2") const char fldResultsDigitTwo[]="\x82\x51";
__declspec(section ".sdata2") const char fldResultsDigitThree[]="\x82\x52";
__declspec(section ".sdata2") const char fldResultsDigitFour[]="\x82\x53";
__declspec(section ".sdata2") const char fldResultsDigitFive[]="\x82\x54";
__declspec(section ".sdata2") const char fldResultsDigitSix[]="\x82\x55";
__declspec(section ".sdata2") const char fldResultsDigitSeven[]="\x82\x56";
__declspec(section ".sdata2") const char fldResultsDigitEight[]="\x82\x57";
__declspec(section ".sdata2") const char fldResultsDigitNine[]="\x82\x58";
const fldResultsDigitTable fldResultsDigitStrings={{fldResultsDigitZero,fldResultsDigitOne,fldResultsDigitTwo,fldResultsDigitThree,fldResultsDigitFour,fldResultsDigitFive,fldResultsDigitSix,fldResultsDigitSeven,fldResultsDigitEight,fldResultsDigitNine}};
const fldResultsElementIconTable fldResultsPopupElementIconIds={{32,33,35,34,36,37}};
const fldResultsLayerDepthTable fldResultsInitialLayerDepths={{-375,-350,-325,-300,-400,-425,-450,-475,-500,-525,-550,-575,-100,-125,-150,-175,-200,-225,-250,-275,-600,-650}};
const char fldResultsSpriteArchivePath[]="/field/HRS_BEND.BIN";
const char fldResultsAbilityLearnedSuffix[]=" was learned!";
const char fldResultsTotalExperienceLabel[]="Total Exp.";
u32 fldResultsMusicHandle;
fldResultsWorkState *fldResultsWork;
s32 fldResultsPhase;
#define W fldResultsWork
#define INPUT (lbl_80311A60[0]->unk8&0x100)
#define SPRITE(id) spriteImageArchiveGetImage(&W->spriteArchive,id)
#define SELECTED(i) (W->memberPanels[i].trackIndices[W->memberPanels[i].currentSlot])
#define START_TRACK(index, mode, delay, x, y, tx, ty) do { \
    fldResultsMotionTrack *selectedTrack=&W->motionTracks[index]; selectedTrack->offsetX=x; selectedTrack->offsetY=y; \
    menuAnimSetMoveTarget(selectedTrack,(u16)(mode),-1,tx,ty); animSetStateAndDelay(selectedTrack,15,(u16)(delay)); \
} while (0)
#define START_EXTRA(index, mode, delay, x, y, tx, ty) do { \
    fldResultsMotionTrack *selectedTrack=&W->popupMotionTracks[index]; selectedTrack->offsetX=x; selectedTrack->offsetY=y; \
    menuAnimSetMoveTarget(selectedTrack,(u16)(mode),-1,tx,ty); animSetStateAndDelay(selectedTrack,15,(u16)(delay)); \
} while (0)
#define QUEUE(kind, delay) do { s16 slot=W->nextSoundSlot; \
    if (slot<14) W->nextSoundSlot=slot+1; else W->nextSoundSlot=0; \
    { fldResultsSoundRequest *sound=&W->soundRequests[slot]; sound->sequenceId=kind; sound->delayFrames=delay; \
      sound->flags=0; sound->flags|=1; sound->repeatInterval=0; } \
} while (0)
#define STOP_TONE() do { s16 j; for (j=0;j<16;j++) if (W->soundRequests[j].sequenceId==25) W->soundRequests[j].flags|=8; W->tallyToneActive=0; } while (0)
#define ENSURE_TONE() do { if (W->tallyToneActive==0) { W->soundRequests[15].sequenceId=25; W->soundRequests[15].delayFrames=0; W->soundRequests[15].flags=2; W->soundRequests[15].repeatInterval=1; W->tallyToneActive=1; } } while (0)
#define COLOR(effect, frames, from, to) do { \
    fldResultsColorTween *selectedEffect=effect; \
    selectedEffect->duration=frames; selectedEffect->delayFrames=0; selectedEffect->elapsedFrames=0; selectedEffect->interpolationFrame=0; \
    selectedEffect->currentColor=from; selectedEffect->startColor=from; selectedEffect->endColor=to; \
    selectedEffect->flags|=2; selectedEffect->flags&=~0x38; \
} while (0)
#define LOOP_COLOR(effect) do { COLOR(effect,15,0xFF160800,0xFF16FF00); (effect)->flags|=0x30; (effect)->flags&=~0x8000; } while (0)
#define CLEAR_SELECTED() do { s16 j; for (j=0;j<W->memberCount;j++) { fldResultsColorTween *effect=&W->colorTweens[SELECTED(j)]; effect->flags&=~8; effect->flags&=~0x8000; } } while (0)
#define SKIP_TRACKS(all) do { s16 j; for (j=0;j<22;j++) if ((all)||j<12||j>=20) { W->motionTracks[j].delayFrames=0; W->colorTweens[j].delayFrames=0; } for (j=0;j<16;j++) W->soundRequests[j].delayFrames=0; } while (0)
#define WAIT_SELECTED(out) do { s16 j; out=0; for (j=0;j<W->memberCount;j++) if (menuAnimIsActive(&W->motionTracks[SELECTED(j)])==1) out++; } while (0)
#define HAS_ITEMS(out) do { s16 j; out=0; for (j=0;j<3;j++) if (W->items[j].itemId>=0) { out=1; break; } } while (0)
#define OPEN_ITEMS() do { START_TRACK(21,8,60,0.0f,120.0f,0.0f,0.0f); QUEUE(6,63); QUEUE(11,68); W->screenState=12; W->popupHideRequests[0]=3; W->popupHideRequests[1]=3; W->popupHideRequests[2]=3; W->popupHideRequests[3]=3; } while (0)

void fldBattleResultsUpdate(void)
{
    if (lbl_803475D8==1) fldResultsPhase=255;
    switch (fldResultsPhase) {
    case 0: case 254:
        fldBattleResultsInitScreen(); spriteImageArchiveLoadFile(&W->spriteArchive,fldResultsSpriteArchivePath); W->archiveLoaded=1; fldResultsPhase=1;
        sndStopMusicIfBank(4); fldResultsMusicHandle=sndQueueMusicSequence(0,1,18); break;
    case 1: fldBattleResultsUpdateScreen(); break;
    case 2: fldResultsPhase=255; break;
    case 255:
        if (W->archiveLoaded==1) { spriteImageArchiveReleaseBuffers(&W->spriteArchive); W->archiveLoaded=0; }
        sndStopHandle(1); if (W!=0) { memFree(W); W=0; } lbl_80346DD4=1; break;
    default: fldResultsPhase=255; break;
    }
}
void fldBattleResultsAllocWork(void)
{
    W=fn_801E1C7C(sizeof(*W)); memset(W,0,sizeof(*W)); lbl_80346DD4=0; fldResultsPhase=0; W->archiveLoaded=0;
}

#define ADD_GROWTH(type) do { s16 k; for (k=0;k<W->memberCount;k++) W->skillProgress[k].contributionsPerTick[type]++; stats->contributionsPerTick[type]++; } while (0)
/* NON_MATCHING: fldBattleResultsInitScreen - initialization loop unrolling, cached record bases and register allocation differ */
void fldBattleResultsInitScreen(void)
{
    fldResultsLayerDepthTable depths=fldResultsInitialLayerDepths;
    s16 entryIndex,subIndex,learnedCount;
    for (entryIndex=0;entryIndex<22;entryIndex++) { START_TRACK(entryIndex,1,0,0.0f,0.0f,0.0f,0.0f); W->layerDepths[entryIndex]=depths.depths[entryIndex]; }
    START_TRACK(21,1,0,0.0f,120.0f,0.0f,120.0f);
    for (entryIndex=0;entryIndex<4;entryIndex++) {
        fldResultsPanelSlots *menu=&W->memberPanels[entryIndex], *extra;
        memset(menu,0,sizeof(*menu)); menu->trackIndices[menu->currentSlot]=entryIndex+4; menu->panelKinds[menu->currentSlot]=1; menu->depths[menu->currentSlot]=W->layerDepths[entryIndex+4];
        extra=&W->popupPanels[entryIndex]; memset(extra,0,sizeof(*extra)); extra->trackIndices[0]=entryIndex+12; extra->panelKinds[0]=entryIndex; extra->depths[0]=W->layerDepths[entryIndex+12];
        START_TRACK(entryIndex+12,1,0,-320.0f,0.0f,-320.0f,0.0f);
        extra->trackIndices[1]=entryIndex+16; extra->panelKinds[1]=entryIndex+4; extra->depths[1]=W->layerDepths[entryIndex+16];
        START_TRACK(entryIndex+16,1,0,-320.0f,0.0f,-320.0f,0.0f);
        for (subIndex=0;subIndex<36;subIndex++) W->memberRewards[entryIndex].learnedAbilities[subIndex]=-1;
        W->memberRewards[entryIndex].active=1;
    }
    W->items[0].itemId=-1; W->items[0].quantity=0; W->items[1].itemId=-1; W->items[1].quantity=0; W->items[2].itemId=-1; W->items[2].quantity=0;
    for (entryIndex=0;entryIndex<16;entryIndex++) { W->soundRequests[entryIndex].sequenceId=-1; W->recentSounds[entryIndex].sequenceId=-1; W->recentSounds[entryIndex].ageFrames=0; }
    if (lbl_803082F8.flags&1) W->backgroundVariant=1; else W->backgroundVariant=0;
    if (lbl_803082F8.flags&2) W->skipSkillExperience=1; else W->skipSkillExperience=0;
    W->experienceRemaining=lbl_803082F8.experiencePerMember; W->skillExperienceRemaining=lbl_803082F8.skillExperienceAward; W->moneyAward=lbl_803082F8.moneyAward; W->moneyTallied=0;
    W->experienceAward=W->experienceRemaining; W->skillExperienceAward=W->skillExperienceRemaining;
    for (entryIndex=0;entryIndex<3;entryIndex++) { W->items[entryIndex].itemId=lbl_803082F8.items[entryIndex].itemId; W->items[entryIndex].quantity=lbl_803082F8.items[entryIndex].quantity; }
    for (entryIndex=0;entryIndex<4;entryIndex++) {
        W->members[entryIndex].characterId=lbl_803082F8.members[entryIndex].characterId;
        if (W->members[entryIndex].characterId>=0) { W->memberRewards[entryIndex].active=lbl_803082F8.members[entryIndex].active; W->memberCount++; }
    }
    for (entryIndex=0;entryIndex<W->memberCount;entryIndex++) {
        fldResultsMemberSnapshot *source=&lbl_803082F8.members[entryIndex];
        fldResultsMember *character=&W->members[entryIndex];
        fldResultsSkillProgress *stats=&W->skillProgress[entryIndex];
        fldResultsMemberRewards *progress=&W->memberRewards[entryIndex];
        character->level=source->level; character->experience=source->experience;
        character->experienceRemaining=character->level>=99 ? -1 : source->experienceRemaining;
        if (progress->active!=0) {
            stats->experienceRemaining[0]=source->skillExperienceRemaining[0]; stats->experienceRemaining[1]=source->skillExperienceRemaining[1]; stats->experienceRemaining[2]=source->skillExperienceRemaining[2];
            stats->experienceRemaining[3]=source->skillExperienceRemaining[3]; stats->experienceRemaining[4]=source->skillExperienceRemaining[4]; stats->experienceRemaining[5]=source->skillExperienceRemaining[5];
            stats->skillLevels[0]=source->skillLevels[0]; stats->skillLevels[1]=source->skillLevels[1]; stats->skillLevels[2]=source->skillLevels[2];
            stats->skillLevels[3]=source->skillLevels[3]; stats->skillLevels[4]=source->skillLevels[4]; stats->skillLevels[5]=source->skillLevels[5];
            switch (source->weaponElement) {
            case 0: ADD_GROWTH(0); break; case 1: ADD_GROWTH(1); break; case 2: ADD_GROWTH(2); break;
            case 3: ADD_GROWTH(3); break; case 4: ADD_GROWTH(4); break; case 5: ADD_GROWTH(5); break;
            }
            progress->statGains[0]=source->statGains[5]; progress->statGains[1]=source->statGains[8]; progress->statGains[2]=source->statGains[6];
            progress->statGains[3]=source->statGains[0]; progress->statGains[4]=source->statGains[2]; progress->statGains[5]=source->statGains[1];
            progress->statGains[6]=source->statGains[3]; progress->statGains[7]=source->statGains[4]; progress->statGains[8]=source->statGains[7];
            learnedCount=0; for (subIndex=0;subIndex<36;subIndex++) if ((source->learnedAbilityBits[subIndex/8]>>(subIndex%8))&1) progress->learnedAbilities[learnedCount++]=subIndex;
        } else for (subIndex=0;subIndex<6;subIndex++) stats->contributionsPerTick[subIndex]=-1;
    }
    for (entryIndex=0;entryIndex<W->memberCount;entryIndex++) for (subIndex=0;subIndex<6;subIndex++) W->skillProgress[entryIndex].experienceTallied[subIndex]=(W->skillProgress[entryIndex].contributionsPerTick[subIndex]<=0 || W->skillProgress[entryIndex].experienceRemaining[subIndex]<0) ? -1 : 0;
    for (entryIndex=0;entryIndex<4;entryIndex++) for (subIndex=0;subIndex<8;subIndex++) if (W->memberRewards[entryIndex].statGains[subIndex]!=0) { W->memberRewards[entryIndex].pendingStatPages=7; break; }
    for (entryIndex=0;entryIndex<4;entryIndex++) for (subIndex=0;subIndex<36;subIndex++) if (W->memberRewards[entryIndex].learnedAbilities[subIndex]>=0) W->memberRewards[entryIndex].pendingAbilityCount++;
    START_TRACK(20,8,10,0.0f,-120.0f,0.0f,0.0f); QUEUE(6,18);
    for (entryIndex=0;entryIndex<W->memberCount;entryIndex++) { START_TRACK(entryIndex,6,entryIndex+10,-320.0f,0.0f,0.0f,0.0f); QUEUE(4,entryIndex+16); }
    if (W->moneyAward<=0) {
        for (entryIndex=0;entryIndex<W->memberCount;entryIndex++) {
            s16 selected=SELECTED(entryIndex);
            if (W->memberRewards[entryIndex].active!=0) { START_TRACK(selected,6,entryIndex+10,320.0f,0.0f,0.0f,0.0f); W->memberPanels[entryIndex].visible[W->memberPanels[entryIndex].currentSlot]=1; QUEUE(6,entryIndex+16); }
            else { START_TRACK(selected,1,0,320.0f,0.0f,320.0f,0.0f); }
        }
    } else for (entryIndex=0;entryIndex<W->memberCount;entryIndex++) { START_TRACK(SELECTED(entryIndex),1,0,320.0f,0.0f,320.0f,0.0f); }
    W->stateFrames=0; W->introShortened=0; W->fadeAlpha=0.0f;
}

#define WAIT_POPUPS(out) do { s16 j; out=0; for (j=0;j<W->memberCount;j++) if (W->pendingPopupCounts[j]!=0 || W->popupHideRequests[j]!=0 || W->popupQueues[j].active[0]!=0 || W->popupQueues[j].active[1]!=0) out++; } while (0)
/* NON_MATCHING: fldBattleResultsUpdateScreen - state-machine loop bases, condition scheduling and register allocation differ */
void fldBattleResultsUpdateScreen(void)
{
    s16 memberIndex,pendingCount,tallying;
    switch (W->screenState) {
    case 0:
        if (W->experienceAward<=0 && W->introShortened==0) { W->stateFrames+=65; W->introShortened=1; }
        if (INPUT) W->stateFrames=85;
        if (W->stateFrames>=85) { for (memberIndex=0;memberIndex<22;memberIndex++) { W->colorTweens[memberIndex].flags|=8; animationFinishImmediately(&W->motionTracks[memberIndex]); } W->screenState=1; W->fadeAlpha=1.0f; }
        if (W->fadeAlpha<1.0f) W->fadeAlpha+=0.1f;
        W->stateFrames++; break;
    case 1:
        if (W->moneyAward<=0) { W->screenState=3; W->tallyToneActive=0; }
        else {
            pendingCount=0; for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) if (menuAnimIsActive(&W->motionTracks[memberIndex])==1) pendingCount++;
            if (pendingCount==0) { W->screenState=2; W->tallyToneActive=1; W->soundRequests[15].sequenceId=25; W->soundRequests[15].delayFrames=0; W->soundRequests[15].flags=2; W->soundRequests[15].repeatInterval=1; LOOP_COLOR(&W->colorTweens[20]); }
        }
        break;
    case 2:
        if (INPUT) { if (W->moneyAward-W->moneyTallied>=W->moneyAward) { W->moneyTallied+=W->moneyAward; tallying=1; } else { W->moneyTallied=W->moneyAward; tallying=0; } }
        else if (W->moneyAward-W->moneyTallied>=14) { W->moneyTallied+=14; tallying=1; }
        else { W->moneyTallied=W->moneyAward; tallying=0; }
        if (tallying==0) {
            for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) {
                s16 track=SELECTED(memberIndex);
                if (W->memberRewards[memberIndex].active!=0) { START_TRACK(track,6,memberIndex,320.0f,0.0f,0.0f,0.0f); W->memberPanels[memberIndex].visible[W->memberPanels[memberIndex].currentSlot]=1; QUEUE(6,memberIndex+6); }
                else { START_TRACK(track,1,0,320.0f,0.0f,320.0f,0.0f); }
            }
            W->screenState=3;
            if (W->tallyToneActive==1) STOP_TONE();
            QUEUE(24,0);
        }
        break;
    case 3:
        WAIT_SELECTED(pendingCount);
        if (pendingCount==0) {
            for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) { LOOP_COLOR(&W->colorTweens[SELECTED(memberIndex)]); }
            LOOP_COLOR(&W->colorTweens[20]); W->stateFrames=0; W->fadeAlpha=1.0f; W->screenState=4; W->stateFrames=0;
            if (W->experienceAward<=0) { if (W->skillExperienceAward<=0) W->screenState=13; W->introShortened=0; }
        }
        break;
    case 4:
        if (INPUT) { fldBattleResultsFinishExperienceTally(); CLEAR_SELECTED(); }
        else if (W->stateFrames>=30) { if (fldBattleResultsAdvanceExperience(14)==0) { W->screenState=5; W->stateFrames=0; CLEAR_SELECTED(); } }
        else W->stateFrames++;
        break;
    case 5:
        WAIT_POPUPS(pendingCount);
        if (pendingCount==0) { pendingCount=0; for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) if (W->memberRewards[memberIndex].pendingStatPages!=0) pendingCount++; if (pendingCount>0) fldBattleResultsSwitchMemberPanels(2,8,60); W->screenState=6; }
        break;
    case 6: case 7: case 8:
        if (INPUT) SKIP_TRACKS(0);
        WAIT_SELECTED(pendingCount);
        if (pendingCount==0) {
            pendingCount=0; for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) if (W->memberRewards[memberIndex].pendingStatPages!=0) pendingCount++;
            if (pendingCount>0) { W->screenState=6; fldBattleResultsSwitchMemberPanels(2,8,60); break; }
            if (W->skipSkillExperience==0 && W->skillExperienceRemaining>0) { fldBattleResultsSwitchMemberPanels(5,8,60); W->stateFrames=0; W->screenState=9; W->popupHideRequests[0]=3; W->popupHideRequests[1]=3; W->popupHideRequests[2]=3; W->popupHideRequests[3]=3; }
            else { HAS_ITEMS(pendingCount); if (pendingCount) { OPEN_ITEMS(); } else { W->screenState=13; W->stateFrames=0; } }
            W->skillTallyStarted=0;
        }
        break;
    case 9:
        if (INPUT) SKIP_TRACKS(1);
        if (W->skillTallyStarted!=0) {
            if (INPUT) { fldBattleResultsAdvanceSkillExperience(W->skillExperienceRemaining); W->screenState=10; CLEAR_SELECTED(); }
            else if (W->stateFrames>=30) {
                if (fldBattleResultsAdvanceSkillExperience(1)==0) {
                    pendingCount=0; for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) if (W->memberRewards[memberIndex].pendingAbilityCount>0) pendingCount++;
                    if (pendingCount>0) { W->screenState=10; CLEAR_SELECTED(); }
                    else { HAS_ITEMS(pendingCount); if (pendingCount) { OPEN_ITEMS(); } else { W->screenState=13; W->stateFrames=0; } }
                }
            } else W->stateFrames++;
        } else {
            WAIT_SELECTED(pendingCount);
            if (pendingCount==0) {
                W->skillTallyStarted=1; for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) { LOOP_COLOR(&W->colorTweens[SELECTED(memberIndex)]); }
                LOOP_COLOR(&W->colorTweens[20]);
                for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) { s16 j; W->popupQueues[memberIndex].skillIncrease=1; for (j=0;j<99;j++) W->popupQueues[memberIndex].events[j]=0; W->popupQueues[memberIndex].displayValues[0]=0; W->popupQueues[memberIndex].displayValues[1]=0; }
            }
        }
        break;
    case 10:
        WAIT_POPUPS(pendingCount);
        if (pendingCount==0) {
            pendingCount=0; for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) if (W->memberRewards[memberIndex].pendingAbilityCount>0) pendingCount++;
            if (pendingCount>0) { fldBattleResultsSwitchMemberPanels(6,8,60); W->screenState=11; }
            else { HAS_ITEMS(pendingCount); if (pendingCount) { OPEN_ITEMS(); } else { W->screenState=13; W->stateFrames=0; } }
        }
        break;
    case 11:
        if (INPUT) SKIP_TRACKS(0);
        WAIT_SELECTED(pendingCount);
        if (pendingCount==0) {
            pendingCount=0; for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) if (W->memberRewards[memberIndex].pendingAbilityCount>0) pendingCount++;
            if (pendingCount>0) { W->screenState=11; fldBattleResultsSwitchMemberPanels(6,8,60); break; }
            HAS_ITEMS(pendingCount); if (pendingCount) { OPEN_ITEMS(); } else { W->screenState=13; W->stateFrames=0; }
            W->skillTallyStarted=0;
        }
        break;
    case 12:
        if (INPUT) SKIP_TRACKS(1);
        if (menuAnimIsActive(&W->motionTracks[21])==0) { W->screenState=13; W->stateFrames=0; }
        break;
    case 13:
        if (INPUT) {
            HAS_ITEMS(pendingCount); if (pendingCount) { START_TRACK(21,8,0,0.0f,0.0f,0.0f,120.0f); QUEUE(4,0); }
            START_TRACK(20,8,0,0.0f,0.0f,0.0f,-120.0f); QUEUE(6,0);
            for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) {
                START_TRACK(memberIndex,6,memberIndex+1,0.0f,0.0f,-320.0f,0.0f); QUEUE(4,memberIndex+7);
                if (W->memberPanels[memberIndex].visible[W->memberPanels[memberIndex].currentSlot]!=0) { START_TRACK(SELECTED(memberIndex),6,memberIndex+1,0.0f,0.0f,320.0f,0.0f); QUEUE(4,memberIndex+7); }
            }
            W->popupHideRequests[0]=2; W->popupHideRequests[1]=2; W->popupHideRequests[2]=2; W->popupHideRequests[3]=2; W->screenState=14; W->stateFrames=0;
        } else W->stateFrames++;
        break;
    case 14:
        if (INPUT) W->stateFrames=40;
        if (W->stateFrames>=18) { fldResultsPhase=2; W->fadeAlpha=0.0f; }
        if (W->stateFrames>=8 && W->fadeAlpha>0.0f) W->fadeAlpha-=0.1f;
        W->stateFrames++; break;
    }
    if (W->fadeAlpha>1.0f) W->fadeAlpha=1.0f;
    fldBattleResultsDrawBackground(W->backgroundVariant); fldBattleResultsDrawRewardTotals(W->experienceRemaining,W->skillExperienceRemaining,W->moneyTallied); fldBattleResultsDrawMembers(); fldBattleResultsDrawItems();
    fldBattleResultsUpdateGrowthPopups(); fldBattleResultsDrawMemberPanels(); fldBattleResultsDrawMembers(); fldBattleResultsUpdateSounds();
}

void fldBattleResultsDrawMemberPanels(void)
{
    s16 panelSlot,memberIndex; fldResultsPanelSlots *menu; fldResultsMemberRewards *rewards;
    for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) { menu=&W->memberPanels[memberIndex]; rewards=&W->memberRewards[memberIndex]; for (panelSlot=0;panelSlot<2;panelSlot++) {
        s16 kind=menu->panelKinds[panelSlot],track=menu->trackIndices[panelSlot]; f32 depth=menu->depths[panelSlot]; s32 integerDepth=(s32)depth;
        switch (kind) {
        case 1: fldBattleResultsDrawMemberExperience(memberIndex,W->members[memberIndex].experience,W->members[memberIndex].experienceRemaining,track,depth); break;
        case 2: fldBattleResultsDrawStatGains(2,memberIndex,rewards->statGains[0],rewards->statGains[1],rewards->statGains[2],rewards->statGains[8],track,(s16)integerDepth); break;
        case 3: fldBattleResultsDrawStatGains(3,memberIndex,rewards->statGains[3],rewards->statGains[4],rewards->statGains[5],-1,track,(s16)integerDepth); break;
        case 4: fldBattleResultsDrawStatGains(4,memberIndex,rewards->statGains[6],-1,rewards->statGains[7],-1,track,(s16)integerDepth); break;
        case 5: fldBattleResultsDrawSkillExperience(memberIndex,&W->skillProgress[memberIndex],track,(s16)integerDepth); break;
        case 6: fldBattleResultsDrawLearnedAbilities(memberIndex,rewards->abilityPages[0][0],rewards->abilityPages[0][1],track,(s16)integerDepth); break;
        case 7: fldBattleResultsDrawLearnedAbilities(memberIndex,rewards->abilityPages[1][0],rewards->abilityPages[1][1],track,(s16)integerDepth); break;
        }
    }}
}

/* NON_MATCHING: fldBattleResultsAdvanceSkillExperience - growth-array induction pointers and reload scheduling differ */
s16 fldBattleResultsAdvanceSkillExperience(s32 steps)
{
    s32 memberIndex,elementIndex;
    for (;steps>0;steps--) if (W->skillExperienceRemaining>0) {
        W->skillExperienceRemaining--; ENSURE_TONE();
        for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) if (W->memberRewards[memberIndex].active!=0) {
            fldResultsSkillProgress *skillProgress=&W->skillProgress[memberIndex];
            for (elementIndex=0;elementIndex<6;elementIndex++) if (skillProgress->contributionsPerTick[elementIndex]!=0 && skillProgress->experienceRemaining[elementIndex]>0) {
                skillProgress->experienceTallied[elementIndex]+=skillProgress->contributionsPerTick[elementIndex];
                if (skillProgress->experienceRemaining[elementIndex]>skillProgress->contributionsPerTick[elementIndex]) skillProgress->experienceRemaining[elementIndex]-=skillProgress->contributionsPerTick[elementIndex];
                else {
                    s32 next; s8 grade; skillProgress->skillLevels[elementIndex]++; grade=skillProgress->skillLevels[elementIndex];
                    if (grade==6 || grade==0) next=-1;
                    else next=lbl_803082F8.progressionTables->skillExperienceThresholds[W->members[memberIndex].characterId][(s8)elementIndex][grade]-lbl_803082F8.progressionTables->skillExperienceThresholds[W->members[memberIndex].characterId][(s8)elementIndex][(s8)(grade-1)];
                    skillProgress->experienceRemaining[elementIndex]=next-(skillProgress->contributionsPerTick[elementIndex]-skillProgress->experienceRemaining[elementIndex]);
                    W->popupQueues[memberIndex].skillIncrease=1; W->popupQueues[memberIndex].events[W->pendingPopupCounts[memberIndex]]=elementIndex; W->pendingPopupCounts[memberIndex]++;
                }
            }
        }
    }
    if (W->skillExperienceRemaining<=0) { W->skillExperienceRemaining=0; if (W->tallyToneActive==1) STOP_TONE(); return 0; }
    return 1;
}

/* NON_MATCHING: fldBattleResultsFinishExperienceTally - threshold scan register allocation and signed pending-level selection differ */
void fldBattleResultsFinishExperienceTally(void)
{
    s32 memberIndex,levelIndex;
    for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) if (W->memberRewards[memberIndex].active!=0) {
        s8 level;
        W->members[memberIndex].experience+=W->experienceRemaining; if (W->members[memberIndex].experience>99999999) W->members[memberIndex].experience=99999999;
        {
            fldResultsMember *character=&W->members[memberIndex];
            s32 *threshold=lbl_803082F8.progressionTables->levelExperienceThresholds[character->characterId];
            for (levelIndex=0;levelIndex<99;levelIndex++) if (threshold[levelIndex]>character->experience) { character->experienceRemaining=threshold[levelIndex]-character->experience; level=levelIndex; break; }
        }
        if (levelIndex>=99) { W->members[memberIndex].experienceRemaining=-1; level=99; }
        {
            s8 pending=W->members[memberIndex].level+W->pendingPopupCounts[memberIndex];
            W->popupQueues[memberIndex].skillIncrease=0;
            W->pendingPopupCounts[memberIndex]+=pending<level ? (s8)(level-pending) : 0;
        }
    }
    W->experienceRemaining=0; W->screenState=5; if (W->tallyToneActive==1) STOP_TONE();
}

/* NON_MATCHING: fldBattleResultsAdvanceExperience - experience record bases and threshold reload scheduling differ */
s16 fldBattleResultsAdvanceExperience(s32 steps)
{
    s32 tick,memberIndex;
    for (tick=0;tick<steps;tick++) if (W->experienceRemaining>0) {
        W->experienceRemaining--; ENSURE_TONE();
        for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) if (W->memberRewards[memberIndex].active!=0) {
            fldResultsMember *character=&W->members[memberIndex]; s8 level;
            W->members[memberIndex].experience++; if (W->members[memberIndex].experience>99999999) W->members[memberIndex].experience=99999999; character=&W->members[memberIndex];
            level=character->level+W->pendingPopupCounts[memberIndex];
            if (level<99) {
                if (character->experienceRemaining>1) { W->popupQueues[memberIndex].skillIncrease=0; W->members[memberIndex].experienceRemaining--; }
                else {
                    s8 next=level+1;
                    if (next==99 || next==0) character->experienceRemaining=-1;
                    else character->experienceRemaining=lbl_803082F8.progressionTables->levelExperienceThresholds[character->characterId][next]-lbl_803082F8.progressionTables->levelExperienceThresholds[character->characterId][next-1];
                    W->pendingPopupCounts[memberIndex]++;
                }
            }
        }
    }
    if (W->experienceRemaining<=0) { W->experienceRemaining=0; if (W->tallyToneActive==1) STOP_TONE(); return 0; }
    return 1;
}

/* NON_MATCHING: fldBattleResultsSwitchMemberPanels - menu field reloads, branch layout and register allocation differ */
s32 fldBattleResultsSwitchMemberPanels(s32 kind,s32 mode,s32 delay)
{
    s16 memberIndex; s32 count=0;
    for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) {
        fldResultsPanelSlots *menu=&W->memberPanels[memberIndex]; fldResultsMemberRewards *rewards=&W->memberRewards[memberIndex];
        s16 change=1,close=1; s32 newKind;
        switch (kind) {
        case 1: newKind=1; break;
        case 2: case 3: case 4:
            if (rewards->pendingStatPages&1) { newKind=kind; rewards->pendingStatPages&=~1; }
            else if (rewards->pendingStatPages&2) { newKind=3; rewards->pendingStatPages&=~2; }
            else if (rewards->pendingStatPages&4) { newKind=4; rewards->pendingStatPages&=~4; }
            else change=0;
            break;
        case 5: newKind=5; if (rewards->active==0) change=0; break;
        case 6: case 7:
            if (rewards->pendingAbilityCount>0) {
                if (rewards->pendingAbilityCount>=2) { rewards->abilityPages[rewards->abilityPageSlot][0]=rewards->learnedAbilities[rewards->nextAbilityIndex]; rewards->abilityPages[rewards->abilityPageSlot][1]=rewards->learnedAbilities[rewards->nextAbilityIndex+1]; rewards->pendingAbilityCount-=2; rewards->nextAbilityIndex+=2; }
                else { rewards->abilityPages[rewards->abilityPageSlot][0]=rewards->learnedAbilities[rewards->nextAbilityIndex]; rewards->abilityPages[rewards->abilityPageSlot][1]=-1; rewards->pendingAbilityCount--; rewards->nextAbilityIndex++; }
                newKind=kind+rewards->abilityPageSlot; rewards->abilityPageSlot^=1;
            } else { change=0; if (menu->panelKinds[menu->currentSlot]!=5) close=0; }
            break;
        }
        if (close && menu->visible[menu->currentSlot]!=0) { START_TRACK(menu->trackIndices[menu->currentSlot],mode,delay,0.0f,0.0f,320.0f,0.0f); menu->visible[W->memberPanels[memberIndex].currentSlot]=0; }
        if (change) {
            s16 track; menu=&W->memberPanels[memberIndex];
            menu->depths[menu->currentSlot]=W->layerDepths[memberIndex+8]; menu->currentSlot^=1;
            if (menu->currentSlot==0) track=memberIndex+4; else track=memberIndex+8;
            menu->trackIndices[menu->currentSlot]=track; menu->panelKinds[menu->currentSlot]=newKind; menu->depths[menu->currentSlot]=W->layerDepths[memberIndex+4];
            START_TRACK(track,mode,delay,320.0f,0.0f,0.0f,0.0f); menu->visible[W->memberPanels[memberIndex].currentSlot]=1; count++; QUEUE(4,mode+delay);
        }
    }
    return count;
}

/* NON_MATCHING: fldBattleResultsUpdateGrowthPopups - animation-buffer field bases and event-shift scheduling differ */
void fldBattleResultsUpdateGrowthPopups(void)
{
    s16 memberIndex; s32 eventIndex;
    for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) {
        fldResultsPanelSlots *menu;
        if (W->screenState>=4) fldBattleResultsUpdateMemberPopups(memberIndex);
        menu=&W->popupPanels[memberIndex];
        if (W->popupQueues[memberIndex].active[menu->currentSlot]!=0) continue;
        if (W->pendingPopupCounts[memberIndex]>0) {
            s16 track,kind;
            menu->depths[menu->currentSlot]=W->layerDepths[memberIndex+16]; menu->currentSlot^=1;
            if (menu->currentSlot==0) { track=memberIndex+12; kind=memberIndex; } else { track=memberIndex+16; kind=memberIndex+4; }
            menu->trackIndices[menu->currentSlot]=track; menu->panelKinds[menu->currentSlot]=kind; menu->depths[menu->currentSlot]=W->layerDepths[memberIndex+12]; menu->visible[0]=1;
            COLOR(&W->colorTweens[track],1,0xFF16C800,0xFF160800);
            W->popupQueues[memberIndex].displayValues[menu->currentSlot]=W->popupQueues[memberIndex].events[0];
            if (W->popupQueues[memberIndex].skillIncrease!=0) for (eventIndex=0;eventIndex<98;eventIndex++) { W->popupQueues[memberIndex].events[eventIndex]=W->popupQueues[memberIndex].events[eventIndex+1]; W->popupQueues[memberIndex].events[eventIndex+1]=0; }
            else W->popupQueues[memberIndex].events[0]++;
            W->popupQueues[memberIndex].active[menu->currentSlot]=1; W->pendingPopupCounts[memberIndex]--;
            if (W->screenState<9) {
                if (W->members[memberIndex].level<99) W->members[memberIndex].level++;
                else { W->popupQueues[memberIndex].active[0]=0; W->popupQueues[memberIndex].active[1]=0; W->pendingPopupCounts[memberIndex]=0; }
            }
        } else if (W->popupHideRequests[memberIndex]>0) {
            switch (W->popupHideRequests[memberIndex]) {
            case 1:
                if (menu->visible[0]!=0) { START_TRACK(memberIndex+12,8,0,0.0f,0.0f,520.0f,0.0f); START_TRACK(memberIndex+16,8,0,0.0f,0.0f,520.0f,0.0f); }
                COLOR(&W->colorTweens[memberIndex],1,0x00160800,0x00160800); W->popupPanels[memberIndex].visible[0]=0; break;
            case 2:
                if (menu->visible[0]!=0) { START_TRACK(memberIndex+12,6,memberIndex,0.0f,0.0f,-320.0f,0.0f); START_TRACK(memberIndex+16,6,memberIndex,0.0f,0.0f,-320.0f,0.0f); }
                COLOR(&W->colorTweens[memberIndex],1,0x00160800,0x00160800); W->popupPanels[memberIndex].visible[0]=0; break;
            case 3:
                if (menu->visible[0]!=0) { START_TRACK(memberIndex+12,8,60,0.0f,0.0f,520.0f,0.0f); START_TRACK(memberIndex+16,8,60,0.0f,0.0f,520.0f,0.0f); }
                COLOR(&W->colorTweens[memberIndex],1,0x00160800,0x00160800); W->popupPanels[memberIndex].visible[0]=0; break;
            }
            W->popupHideRequests[memberIndex]=0;
        }
    }
}

/* NON_MATCHING: fldBattleResultsUpdateMemberPopups - popup menu bases and effect-flag reload scheduling differ */
void fldBattleResultsUpdateMemberPopups(s16 memberIndex)
{
    worldMapSpriteImageView *sprite=SPRITE(20); s16 popupSlot;
    for (popupSlot=0;popupSlot<2;popupSlot++) {
        fldResultsPanelSlots *menu=&W->popupPanels[memberIndex];
        s16 track=menu->trackIndices[popupSlot],kind=menu->panelKinds[popupSlot];
        if (W->popupQueues[memberIndex].active[popupSlot]!=0) {
            switch (W->popupQueues[memberIndex].frames[popupSlot]) {
            case 0:
                START_TRACK(track,3,0,-240.0f,0.0f,0.0f,0.0f);
                if (W->screenState<9) { QUEUE(16,0); if (!(W->colorTweens[memberIndex].flags&0x30)) { COLOR(&W->colorTweens[memberIndex],15,0xFF16FF00,0x0016FF00); W->colorTweens[memberIndex].flags|=0x30; W->colorTweens[memberIndex].flags&=~0x8000; } }
                else { QUEUE(26,0); }
                break;
            case 3: COLOR(&W->colorTweens[track],7,0xFF160800,0xFF16C800); START_EXTRA(kind,15,0,0.0f,0.0f,0.0f,-16.0f); break;
            case 5: { u32 color=sprite->quads->argbColor; COLOR(&W->popupColorTweens[kind],2,color,color|0xFF000000); break; }
            case 18: { u32 color=sprite->quads->argbColor; COLOR(&W->popupColorTweens[kind],2,color|0xFF000000,color&0xFFFFFF); break; }
            case 22: W->popupQueues[memberIndex].active[popupSlot]=0; W->popupQueues[memberIndex].frames[popupSlot]=-1; break;
            }
            W->popupQueues[memberIndex].frames[popupSlot]++;
        }
        fldBattleResultsDrawGrowthPopup(memberIndex,&W->popupPanels[memberIndex],popupSlot);
    }
}

#define DRAW_AT(id,x,y,selector) do { drawn=SPRITE(id); drawn->positionX=x; drawn->positionY=y; spriteDrawImageQuadsWithStateDefaultTexture(drawn,0,selector,1,depth,0.0f,1.0f,1.0f); } while (0)
#define DRAW_COLORED(id,x,y,selector,color) do { u32 saved,tint=color; drawn=SPRITE(id); saved=drawn->quads->argbColor; drawn->positionX=x; drawn->positionY=y; drawn->quads->argbColor=tint; spriteDrawImageQuadsWithStateDefaultTexture(drawn,0,selector,1,depth,0.0f,1.0f,1.0f); drawn->quads->argbColor=saved; } while (0)
#define UPDATE_TRACK(index) do { fldBattleResultsUpdateColorTween(&W->colorTweens[index]); animated=&W->motionTracks[index]; animationUpdate(animated); } while (0)
/* NON_MATCHING: fldBattleResultsDrawGrowthPopup - sprite coordinate conversions, saved-color registers and drawing temporaries differ */
void fldBattleResultsDrawGrowthPopup(s16 memberIndex,fldResultsPanelSlots *menu,s16 popupSlot)
{
    worldMapSpriteImageView *drawn;
    fldResultsElementIconTable elementIcons=fldResultsPopupElementIconIds;
    s16 track=menu->trackIndices[popupSlot],kind=menu->panelKinds[popupSlot],dx,dy;
    fldResultsColorTween *effect=&W->colorTweens[track],*extra=&W->popupColorTweens[kind];
    f32 depth,extraX,extraY; s32 x,y; fldResultsMotionTrack *mainTrack,*extraTrack;
    fldBattleResultsUpdateColorTween(effect); fldBattleResultsUpdateColorTween(extra); mainTrack=&W->motionTracks[track]; extraTrack=&W->popupMotionTracks[kind]; animationUpdate(mainTrack); animationUpdate(extraTrack);
    dx=(s32)mainTrack->offsetX; dy=(s32)mainTrack->offsetY; depth=menu->depths[popupSlot];
    if (W->popupQueues[memberIndex].skillIncrease==0 && W->popupQueues[memberIndex].displayValues[popupSlot]==0) {
        x=dx+172; y=memberIndex*64+dy+120; DRAW_AT(18,x,y,0); depth+=0.05f*drawn->quadCount;
        DRAW_COLORED(19,x,y,0,effect->currentColor); depth+=0.05f*drawn->quadCount;
        extraY=memberIndex*64+dy+(s16)(s32)extraTrack->offsetY+139;         extraX=dx+(s16)(s32)extraTrack->offsetX+174;
        DRAW_COLORED(20,extraX,extraY,1,extra->currentColor); depth+=0.05f*drawn->quadCount; DRAW_AT(21,x,y,0);
    } else if (W->popupQueues[memberIndex].skillIncrease!=0) {
        x=dx+146; y=memberIndex*64+dy+120; DRAW_AT(59,x,y,0); depth+=0.05f*drawn->quadCount;
        DRAW_COLORED(60,x,y,0,effect->currentColor); depth+=0.05f*drawn->quadCount;
        extraY=memberIndex*64+dy+(s16)(s32)extraTrack->offsetY+139;         extraX=dx+(s16)(s32)extraTrack->offsetX+146;
        DRAW_COLORED(61,extraX,extraY,1,extra->currentColor); depth+=0.05f*drawn->quadCount;
        DRAW_AT(62,x,y,0); depth+=0.05f*drawn->quadCount; DRAW_AT(elementIcons.imageIds[W->popupQueues[memberIndex].displayValues[popupSlot]],dx+152,memberIndex*64+dy+118,0);
    } else {
        f32 saved; s32 value;
        x=dx+146; y=memberIndex*64+dy+120; DRAW_AT(55,x,y,0); depth+=0.05f*drawn->quadCount;
        DRAW_COLORED(56,x,y,0,effect->currentColor); depth+=0.05f*drawn->quadCount;
        extraY=memberIndex*64+dy+(s16)(s32)extraTrack->offsetY+139;         extraX=dx+(s16)(s32)extraTrack->offsetX+146;
        DRAW_COLORED(57,extraX,extraY,1,extra->currentColor); depth+=0.05f*drawn->quadCount; DRAW_AT(58,x,y,0); depth+=0.05f*drawn->quadCount;
        saved=textGetPriority(); depth+=1.25f; textSetPriority(depth); textPushColor(); textSetColor(0xFF160800);
        value=W->popupQueues[memberIndex].displayValues[popupSlot]+1;
        { fldResultsDigitTable digits=fldResultsDigitStrings; value=W->popupQueues[memberIndex].displayValues[popupSlot]+1;
          if (value<10) textQueueString((s16)(dx+152),(s16)(memberIndex*64+dy+118),digits.strings[value]);
          else textQueueDecimalNumber((s16)(dx+152),(s16)(memberIndex*64+dy+118),value,0xC002); }
        depth+=1.25f; textSetPriority(depth); textSetColor(0xFF16FF00);
        { fldResultsDigitTable digits=fldResultsDigitStrings; value=W->popupQueues[memberIndex].displayValues[popupSlot]+1;
          if (value<10) textQueueString((s16)(dx+151),(s16)(memberIndex*64+dy+117),digits.strings[value]);
          else textQueueDecimalNumber((s16)(dx+151),(s16)(memberIndex*64+dy+117),value,0xC002); }
        textPopColor(1); textSetPriority(saved);
    }
}

/* NON_MATCHING: fldBattleResultsDrawLearnedAbilities - skill-row loop induction and text-buffer register allocation differ */
void fldBattleResultsDrawLearnedAbilities(s16 memberIndex,s32 firstAbility,s32 secondAbility,s32 track,f32 depth)
{
    worldMapSpriteImageView *drawn; fldResultsMotionTrack *animated;
    fldResultsElementIconTable elementIcons=fldResultsAbilityElementIconIds;
    f32 saved=textGetPriority(); s16 dx,dy,abilityRow;
    textPushColor(); textSetColor(0xFF160800); UPDATE_TRACK(track);
    dx=(s32)animated->offsetX; dy=(s32)animated->offsetY;
    DRAW_AT(9,dx+328,memberIndex*64+dy+88,0); depth+=0.05f*drawn->quadCount; DRAW_AT(22,dx+328,memberIndex*64+dy+88,0); depth+=0.05f*drawn->quadCount;
    for (abilityRow=0;abilityRow<2;abilityRow++) {
        s32 ability=abilityRow==0 ? firstAbility : secondAbility;
        if (ability>=0) {
            char text[24]; s16 y=memberIndex*64+dy+94+abilityRow*24;
            DRAW_AT(elementIcons.imageIds[lbl_802C4BF0[ability].elementIndex],dx+344,y,0); depth+=0.05f*drawn->quadCount; textSetPriority(depth);
            strcpy(text,lbl_802C4BF0[ability].name); strcat(text,fldResultsAbilityLearnedSuffix); textQueueString((s16)(dx+368),y,text); depth+=1.25f;
        }
    }
    textSetPriority(saved); textPopColor(1);
}

__declspec(section ".sdata2") const char fldResultsUnavailableSkillExperienceText[]="----";
/* NON_MATCHING: fldBattleResultsDrawSkillExperience - stat-row coordinate and font-depth register allocation differ */
void fldBattleResultsDrawSkillExperience(s16 memberIndex,fldResultsSkillProgress *skillProgress,s16 track,f32 depth)
{
    worldMapSpriteImageView *drawn; fldResultsMotionTrack *animated;
    fldResultsSkillExperienceLayout points=fldResultsSkillExperiencePositions;
    f32 saved=textGetPriority(),normal,highlight; s16 dx,dy,row,elementIndex;
    textPushColor(); textSetColor(0xFF160800); UPDATE_TRACK(track);
    dx=(s32)animated->offsetX; dy=(s32)animated->offsetY; row=memberIndex*64;
    DRAW_AT(9,dx+328,row+dy+88,0); depth+=0.05f*drawn->quadCount; DRAW_AT(23,dx+328,row+dy+88,0); depth+=0.05f*drawn->quadCount;
    normal=depth; highlight=1.25f+depth; textSetPriority(normal);
    for (elementIndex=0;elementIndex<6;elementIndex++) {
        s16 x=dx+points.positions[elementIndex].x,y=row+dy+points.positions[elementIndex].y;
        textSetColor(0xFF160800);
        if (skillProgress->experienceRemaining[elementIndex]>0) {
            if (skillProgress->contributionsPerTick[elementIndex]>=0) {
                textSetPriority(normal); textQueueDecimalNumber(x,y,skillProgress->experienceRemaining[elementIndex],0xC004); normal+=0.1f;
                if (skillProgress->contributionsPerTick[elementIndex]>0) {
                    if (W->screenState==9) textSetColor(W->colorTweens[SELECTED(memberIndex)].currentColor); else textSetColor(0xFF16FF00);
                    textSetPriority(highlight); textQueueDecimalNumber((s16)(x-1),(s16)(y-1),skillProgress->experienceRemaining[elementIndex],0xC004); highlight+=0.1f;
                }
            }
        } else { textSetPriority(normal); textQueueString(x,y,fldResultsUnavailableSkillExperienceText); normal+=0.1f; }
    }
    textPopColor(1); textSetPriority(saved);
}

__declspec(section ".sdata2") const char fldResultsGainPrefix[]="+";
/* NON_MATCHING: fldBattleResultsDrawStatGains - reward-coordinate loop unrolling and value registers differ */
void fldBattleResultsDrawStatGains(s16 kind,s16 memberIndex,s32 topLeftGain,s32 topRightGain,s32 bottomLeftGain,s32 bottomRightGain,s16 track,f32 depth)
{
    worldMapSpriteImageView *drawn; fldResultsMotionTrack *animated;
    fldResultsStatGainLayout points=fldResultsStatGainPositions;
    s32 values[4]; f32 saved; s16 dx,dy,row,gainIndex,panelImageId;
    values[0]=topLeftGain; values[1]=topRightGain; values[2]=bottomLeftGain; values[3]=bottomRightGain;
    saved=textGetPriority(); textPushColor(); textSetColor(0xFF160800); UPDATE_TRACK(track);
    dx=(s32)animated->offsetX; dy=(s32)animated->offsetY; row=memberIndex*64;
    DRAW_AT(9,dx+328,row+dy+88,0); depth+=0.05f*drawn->quadCount;
    switch (kind) { case 2: panelImageId=13; break; case 3: panelImageId=14; break; default: panelImageId=12; break; }
    DRAW_AT(panelImageId,dx+328,row+dy+88,0); depth+=0.05f*drawn->quadCount; textSetPriority(depth);
    for (gainIndex=0;gainIndex<4;gainIndex++) if (values[gainIndex]>=0) {
        points.positions[gainIndex].x+=dx; points.positions[gainIndex].y+=row+dy;
        if (values[gainIndex]<1000) textQueueString(points.positions[gainIndex].x,points.positions[gainIndex].y,fldResultsGainPrefix);
        textQueueDecimalNumber((s16)(points.positions[gainIndex].x+2),points.positions[gainIndex].y,values[gainIndex],0xC004);
    }
    textSetPriority(depth+10.0f); textSetColor(0xFF16FF00);
    for (gainIndex=0;gainIndex<4;gainIndex++) if (values[gainIndex]>0) {
        points.positions[gainIndex].x--; points.positions[gainIndex].y--;
        if (values[gainIndex]<1000) textQueueString(points.positions[gainIndex].x,points.positions[gainIndex].y,fldResultsGainPrefix);
        textQueueDecimalNumber((s16)(points.positions[gainIndex].x+2),points.positions[gainIndex].y,values[gainIndex],0xC004);
    }
    textSetPriority(saved); textPopColor(1);
}

__declspec(section ".sdata2") const char fldResultsNextLevelLabel[]="Next";
__declspec(section ".sdata2") const char fldResultsUnavailableNextLevelText[]="-------";
/* NON_MATCHING: fldBattleResultsDrawMemberExperience - coordinate conversion scheduling and saved drawing registers differ */
void fldBattleResultsDrawMemberExperience(s16 memberIndex,s32 experience,s32 experienceRemaining,s16 track,f32 depth)
{
    worldMapSpriteImageView *drawn; fldResultsMotionTrack *animated;
    f32 saved=textGetPriority(); s16 dx,dy; s32 row;
    textPushColor(); textSetColor(0xFF160800); UPDATE_TRACK(track);
    dx=(s32)animated->offsetX; dy=(s32)animated->offsetY; row=memberIndex*64;
    DRAW_AT(9,dx+328,row+dy+88,0); depth+=0.05f*drawn->quadCount; DRAW_AT(22,dx+328,row+dy+88,0); depth+=0.05f*drawn->quadCount;
    textSetPriority(depth); textQueueString((s16)(dx+352),(s16)(row+dy+94),fldResultsTotalExperienceLabel);
    textQueueString((s16)(dx+352),(s16)(row+dy+118),fldResultsNextLevelLabel);
    textQueueDecimalNumber((s16)(dx+504),(s16)(row+dy+94),experience,0xC008);
    if (experienceRemaining>=0) textQueueDecimalNumber((s16)(dx+516),(s16)(row+dy+118),experienceRemaining,0xC007);
    else textQueueString((s16)(dx+516),(s16)(row+dy+118),fldResultsUnavailableNextLevelText);
    textPopColor(1); textSetPriority(saved);
}

__declspec(section ".sdata2") const char fldResultsItemQuantitySeparator[]="\x82\x77";
/* NON_MATCHING: fldBattleResultsDrawItems - item-category branches and row-coordinate temporaries differ */
void fldBattleResultsDrawItems(void)
{
    worldMapSpriteImageView *drawn; fldResultsMotionTrack *animated;
    fldResultsItemIconTable itemIcons=fldResultsItemIconIds;
    f32 saved=textGetPriority(),depth; s16 dx,dy,itemRow;
    UPDATE_TRACK(21); dx=(s32)animated->offsetX; dy=(s32)animated->offsetY;
    textPushColor(); textSetColor(0xFF160800); depth=W->layerDepths[21];
    DRAW_AT(8,dx+158,dy+360,0); depth+=0.05f*drawn->quadCount; DRAW_AT(10,dx+158,dy+360,0); depth+=0.05f*drawn->quadCount;
    for (itemRow=0;itemRow<3;itemRow++) if (W->items[itemRow].itemId>=0) {
        s16 item=W->items[itemRow].itemId,category=itemGetCategory(item),index=category;
        if (category==0) {
            if (item==71 || item==73) index=8; else if (item==72) index=9;
            else if (item<16) index=8; else if (item<32) index=9; else if (item<48) index=10;
            else if (item<58) index=11; else if (item<64) index=12; else index=13;
        } else if (category==5) {
            switch (lbl_802D7E4C[item-400].unk12) { case 1: index=15; break; case 2: index=16; break; case 3: index=17; break; default: index=14; break; }
        }
        DRAW_AT(itemIcons.imageIds[index],dx+216,dy+371+itemRow*25,0); depth+=0.05f*drawn->quadCount; textSetPriority(depth);
        textQueueString((s16)(dx+240),(s16)(dy+371+itemRow*25),itemGetName(item));
        textQueueString((s16)(dx+432),(s16)(dy+371+itemRow*25),fldResultsItemQuantitySeparator);
        textQueueDecimalNumber((s16)(dx+454),(s16)(dy+371+itemRow*25),W->items[itemRow].quantity,0xC002); depth+=0.8f;
    }
    textPopColor(1); textSetPriority(saved);
}

__declspec(section ".sdata2") const char fldResultsLevelLabel[]="Lv";
/* NON_MATCHING: fldBattleResultsDrawMembers - character-row coordinate and identifier register allocation differ */
void fldBattleResultsDrawMembers(void)
{
    worldMapSpriteImageView *drawn; fldResultsMotionTrack *animated;
    f32 saved=textGetPriority(),depth; s16 memberIndex,dx,dy;
    for (memberIndex=0;memberIndex<W->memberCount;memberIndex++) {
        u8 characterId=W->members[memberIndex].characterId;
        textPushColor(); textSetColor(0xFF160800); UPDATE_TRACK(memberIndex);
        dx=(s32)animated->offsetX; dy=(s32)animated->offsetY; depth=W->layerDepths[memberIndex];
        DRAW_AT(15,dx-8,dy+88+memberIndex*64,0); depth+=0.05f*drawn->quadCount; DRAW_AT(16,dx-8,dy+88+memberIndex*64,0); depth+=0.05f*drawn->quadCount;
        DRAW_AT(17,dx-8,dy+88+memberIndex*64,0); depth+=0.05f*drawn->quadCount; DRAW_AT(characterId+24,dx+16,dy+86+memberIndex*64,0); depth+=0.05f*drawn->quadCount;
        textSetPriority(depth); textQueueString((s16)(dx+78),(s16)(dy+94+memberIndex*64),(char *)gameState.characters[characterId].name);
        textQueueString((s16)(dx+216),(s16)(dy+94+memberIndex*64),fldResultsLevelLabel);
        textQueueDecimalNumber((s16)(dx+240),(s16)(dy+94+memberIndex*64),W->members[memberIndex].level,0xC002);
        textSetPriority(depth+1.25f); textSetColor(W->colorTweens[memberIndex].currentColor);
        textQueueDecimalNumber((s16)(dx+239),(s16)(dy+93+memberIndex*64),W->members[memberIndex].level,0xC002); textPopColor(1);
    }
    textSetPriority(saved);
}

/* NON_MATCHING: fldBattleResultsDrawRewardTotals - number-coordinate and highlight-condition scheduling differ */
void fldBattleResultsDrawRewardTotals(s32 experience,s32 skillExperience,s32 money)
{
    worldMapSpriteImageView *drawn; fldResultsMotionTrack *animated;
    f32 depth,saved; s16 dx,dy;
    UPDATE_TRACK(20); dx=(s32)animated->offsetX; dy=(s32)animated->offsetY; depth=W->layerDepths[20];
    DRAW_AT(6,dx+71,dy,0); depth+=0.05f*drawn->quadCount; DRAW_AT(7,dx+71,dy,0); depth+=0.05f*drawn->quadCount;
    saved=textGetPriority(); textPushColor(); textSetPriority(depth); textSetColor(0xFF160800);
    textQueueDecimalNumber((s16)(dx+151),(s16)(dy+36),experience,0xC008); textQueueDecimalNumber((s16)(dx+374),(s16)(dy+36),skillExperience,0xC004);
    textQueueDecimalNumber((s16)(dx+431),(s16)(dy+36),money,0xC008); textSetPriority(depth+1.25f);
    if (W->experienceRemaining>0 && W->screenState>2) { textSetColor(W->colorTweens[20].currentColor); textQueueDecimalNumber((s16)(dx+150),(s16)(dy+35),experience,0xC008); }
    if (W->screenState==9 && W->skillExperienceRemaining>0 && W->skillTallyStarted!=0) { textSetColor(W->colorTweens[20].currentColor); textQueueDecimalNumber((s16)(dx+373),(s16)(dy+35),skillExperience,0xC004); }
    if (W->screenState==2) { textSetColor(W->colorTweens[20].currentColor); textQueueDecimalNumber((s16)(dx+430),(s16)(dy+35),money,0xC008); }
    textPopColor(1); textSetPriority(saved);
}

void fldBattleResultsDrawBackground(s16 variant)
{
    f32 depth=-10000.0f,alpha=W->fadeAlpha;
    worldMapSpriteImageView *sprite=SPRITE(0); spriteDrawImageQuadsWithStateDefaultTexture(sprite,0,0,0,depth,0.0f,alpha,1.0f); depth+=0.05f*sprite->quadCount;
    if (variant!=0) sprite=SPRITE(2); else sprite=SPRITE(1); spriteDrawImageQuadsWithStateDefaultTexture(sprite,0,0,0,depth,0.0f,alpha,1.0f); depth+=0.05f*sprite->quadCount;
    sprite=SPRITE(3); spriteDrawImageQuadsWithStateDefaultTexture(sprite,0,1,1,depth,0.0f,alpha,1.0f); depth+=0.05f*sprite->quadCount;
    sprite=SPRITE(4); spriteDrawImageQuadsWithStateDefaultTexture(sprite,0,0,0,depth,0.0f,alpha,1.0f); depth+=0.05f*sprite->quadCount;
    sprite=SPRITE(5); spriteDrawImageQuadsWithStateDefaultTexture(sprite,0,0,1,depth,0.0f,alpha,1.0f); depth+=0.05f*sprite->quadCount;
    sprite=SPRITE(11); spriteDrawImageQuadsWithStateDefaultTexture(sprite,0,0,1,depth,0.0f,1.0f,1.0f);
}

/* NON_MATCHING: fldBattleResultsUpdateColorTween - channel conversion order and interpolation register allocation differ */
void fldBattleResultsUpdateColorTween(fldResultsColorTween *effect)
{
    f32 alpha,red,green,blue,alphaStep,redStep,greenStep,blueStep;
    if (effect->flags&0x80 || !(effect->flags&2)) return;
    if (effect->flags&8) { effect->currentColor=effect->endColor; effect->duration=0; effect->flags&=~0x3A; return; }
    if (effect->delayFrames!=0) { effect->delayFrames--; return; }
    blue=(s32)(effect->startColor&255); blueStep=(blue-(s32)(effect->endColor&255))/effect->duration;
    green=(s32)((effect->startColor>>8)&255); greenStep=(green-(s32)((effect->endColor>>8)&255))/effect->duration;
    red=(s32)((effect->startColor>>16)&255); redStep=(red-(s32)((effect->endColor>>16)&255))/effect->duration;
    alpha=(s32)(effect->startColor>>24); alphaStep=(alpha-(s32)(effect->endColor>>24))/effect->duration;
    if (effect->duration-1>=effect->elapsedFrames) {
        u32 current=(((s32)(alpha-alphaStep*effect->interpolationFrame)&255)<<24)|(((s32)(red-redStep*effect->interpolationFrame)&255)<<16)|(((s32)(green-greenStep*effect->interpolationFrame)&255)<<8)|((s32)(blue-blueStep*effect->interpolationFrame)&255);
        if (effect->duration>=effect->elapsedFrames && (effect->flags&0x20) && (effect->flags&0x8000)) effect->interpolationFrame--; else effect->interpolationFrame++;
        effect->currentColor=current; effect->elapsedFrames++;
    } else if (effect->flags&0x10) {
        if (effect->flags&0x20) effect->flags^=0x8000; else { effect->currentColor=effect->startColor; effect->interpolationFrame=0; }
        effect->elapsedFrames=0;
    } else { effect->currentColor=effect->endColor; effect->duration=0; effect->flags&=~2; }
}

#define PLAY_SOUND() do { s16 k,found=0; for (k=0;k<16;k++) if (W->recentSounds[k].sequenceId==sound->sequenceId) { found=1; break; } \
    if (found) sound->handle=0; else { W->recentSounds[W->recentSoundWriteIndex].sequenceId=sound->sequenceId; W->recentSoundWriteIndex++; sound->handle=sndPlaySequence(channel,1,(s8)sound->sequenceId); } } while (0)
/* NON_MATCHING: fldBattleResultsUpdateSounds - sound deduplication loop branches and queue register allocation differ */
void fldBattleResultsUpdateSounds(void)
{
    s16 requestIndex;
    W->recentSoundWriteIndex=0;
    for (requestIndex=0;requestIndex<16;requestIndex++) if (W->recentSounds[requestIndex].sequenceId!=-1) {
        if (W->recentSounds[requestIndex].ageFrames>=2) { W->recentSounds[requestIndex].sequenceId=-1; W->recentSounds[requestIndex].ageFrames=0; } else W->recentSounds[requestIndex].ageFrames++;
    }
    for (requestIndex=0;requestIndex<16;requestIndex++) {
        fldResultsSoundRequest *sound=&W->soundRequests[requestIndex]; s16 triggered=0;
        if (sound->sequenceId>=0) {
            if (sound->delayFrames>0) sound->delayFrames--;
            else {
                s32 channel; switch (sound->sequenceId) { case 25: channel=1; break; case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24: default: channel=8; break; }
                if (sound->flags&1) { PLAY_SOUND(); sound->flags&=~1; sound->sequenceId=-1; triggered=1; }
                if (sound->flags&2) { PLAY_SOUND(); sound->flags&=~2; triggered=1; }
                if (sound->flags&4) { PLAY_SOUND(); sound->delayFrames=sound->repeatInterval; }
                if (sound->handle==0) { sound->sequenceId=-1; sound->flags=0; sound->delayFrames=0; sound->repeatInterval=0; }
            }
        }
        if (triggered==0 && sound->flags==8) { sndStopHandle(sound->handle); sound->flags&=~0xB; sound->sequenceId=-1; }
    }
}
