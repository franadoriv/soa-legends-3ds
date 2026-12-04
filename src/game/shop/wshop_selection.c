/* UNIT_STATUS: Matching */
#include "game/shop/wshop_selection.h"

#pragma dont_inline on

typedef WshopMenuAnimation Animation;

extern WshopChoiceInput *lbl_80311A60[6];
extern u8 lbl_803473BF;
extern void menuAnimSetMoveTargetX(Animation *,u16,s32,f32),menuAnimSetMoveTargetY(Animation *,u16,s32,f32);
extern void animSetStateAndDelay(Animation *,u16,s32),finishAllChildAnimations(UnkTask *);
extern s32 menuAnimIsActive(Animation *),inputGetButtonPressWithRepeat(s32,s32);

#define W ((WshopMenuWork *)task->unk24)
#define CHILD(index) (W->children[index])
#define A(index) (CHILD(index)->primaryAnimation)
#define FLAG(index) (((WshopChoiceAnimation *)A(index))->fields.fadeEnabled)
#define STEP (W->menuState)
#define STATE (task->unk19[0])
#define BUTTONS (lbl_80311A60[0]->pressedButtons)
#define HELD (lbl_80311A60[0]->heldButtons)
#define INPUT(key) inputGetButtonPressWithRepeat(0,key)
#define COMMAND(index,command,delay) animSetStateAndDelay(A(index),command,delay)
#define X(index,value,mode,delay) do { menuAnimSetMoveTargetX(A(index),6,mode,value); COMMAND(index,15,delay); } while(0)
#define Y(index,value,mode,delay) do { menuAnimSetMoveTargetY(A(index),6,mode,value); COMMAND(index,15,delay); } while(0)
#define WAIT(index) menuAnimIsActive(A(index))
#define HIGHLIGHT(index,selection) do { u32 command=20; if(W->menuSelection==(selection)) command=21; COMMAND(index,(u16)command,0); } while(0)
#define SELECT_BEGIN() do { Y(1,164.0f,4,0); } while(0)
#define READY() do { COMMAND(0,20,0); COMMAND(1,20,0); COMMAND(3,21,0); STEP=2; W->menuSelection=0; } while(0)
#define RETURN_READY() do { \
    s32 skip=INPUT(1); \
    if(skip) { finishAllChildAnimations(task); STEP=3; } \
    else { s32 busy=WAIT(4); if(busy==0) STEP=3; } \
} while(0)

void wshopDiscoverySelectUpdate(UnkTask *task)
{
    switch(STEP) {
    case 0:
        X(0,-8.0f,4,0); X(1,-8.0f,4,2); X(3,-8.0f,4,4);
        X(4,-8.0f,4,6); X(5,-8.0f,4,8); X(6,-8.0f,4,10); STEP=1; break;
    case 1:
        if(!WAIT(6)) {
ready:
            READY();
        } else if(BUTTONS&0x100) { finishAllChildAnimations(task); goto ready; }
        break;
    case 2:
        if(!WAIT(3) && !WAIT(4) && !WAIT(5) && !WAIT(6)) { STEP=3; break; }
        if((HELD&8) && (HELD&4)) { finishAllChildAnimations(task); STEP=3; }
        break;
    case 3:
        if(INPUT(1)) { STEP=10; wshopPlaySound(5); break; }
        if(INPUT(4)) {
            if(W->menuSelection==0) W->menuSelection=4;
            W->menuSelection--;
        } else if(INPUT(5)) {
            W->menuSelection++; if(W->menuSelection==4) W->menuSelection=0;
        } else goto confirm;
        wshopPlaySound(4); HIGHLIGHT(3,0); HIGHLIGHT(4,1); HIGHLIGHT(5,2); HIGHLIGHT(6,3); break;
confirm:
            if(!(BUTTONS&0x100)) break;
            finishAllChildAnimations(task); wshopReplaceSound(2);
            switch(W->menuSelection) {
            case 0:
                SELECT_BEGIN(); Y(3,100.0f,-1,0); X(4,-260.0f,-1,0); X(5,-260.0f,4,1); X(6,-260.0f,4,2);
                W->submenuState=0; STEP=4; break;
            case 1:
                SELECT_BEGIN(); Y(4,100.0f,-1,0); X(3,-260.0f,-1,0); X(5,-260.0f,4,1); X(6,-260.0f,4,2);
                W->submenuState=0; STEP=6; break;
            case 2:
                X(1,-260.0f,4,0); X(3,-260.0f,-1,0); X(4,-260.0f,4,0); Y(5,100.0f,-1,1); X(6,-260.0f,4,2);
                W->submenuState=0; STEP=8; break;
            case 3: STEP=10; break;
            }
            break;

    case 8:
        if(!WAIT(1)) { STEP=9; FLAG(5)=0; COMMAND(5,20,0); }
        break;
    case 9: STATE=10; STEP=17; break;
    case 4:
        if(!WAIT(1)) { STEP=5; FLAG(3)=0; COMMAND(3,20,0); }
        break;
    case 5: STATE=8; STEP=13; break;
    case 6:
        if(!WAIT(1)) { STEP=7; FLAG(4)=0; COMMAND(4,20,0); }
        break;
    case 7: STATE=9; STEP=15; break;
    case 10:
        COMMAND(0,21,0); COMMAND(1,21,0); COMMAND(3,20,0);
        COMMAND(4,20,0); COMMAND(5,20,0); COMMAND(6,20,0); STEP=11; break;
    case 11:
        if(!WAIT(0)) {
            X(0,-260.0f,5,0); X(1,-260.0f,5,2); X(3,-260.0f,5,4);
            X(4,-260.0f,5,6); X(5,-260.0f,5,8); X(6,-260.0f,5,10); STEP=12;
        } else if(INPUT(1)) { finishAllChildAnimations(task); STEP=12; }
        break;
    case 12: if(!WAIT(6)) STATE=12; break;
    case 17:
        FLAG(5)=1; COMMAND(5,21,0); STEP=18;
    case 18:
        if(!WAIT(5)) {
            X(1,-8.0f,5,0); Y(5,276.0f,-1,0); X(4,-8.0f,-1,0); X(3,-8.0f,5,1); X(6,-8.0f,5,2); STEP=19;
        }
        break;
    case 13:
        FLAG(3)=1; COMMAND(3,21,0); STEP=14;
    case 14:
        if(!WAIT(3)) {
            Y(1,100.0f,5,0); Y(3,148.0f,-1,0); X(4,-8.0f,-1,0); X(5,-8.0f,5,1); X(6,-8.0f,5,2); STEP=19;
        }
        break;
    case 15:
        FLAG(4)=1; COMMAND(4,21,0); STEP=16;
    case 16:
        if(!WAIT(4)) {
            Y(1,100.0f,5,0); Y(4,212.0f,-1,0); X(3,-8.0f,-1,0); X(5,-8.0f,5,1); X(6,-8.0f,5,2); STEP=19;
        }
        break;
    case 19: RETURN_READY(); break;
    }
}

void wshopBuySellSelectUpdate(UnkTask *task)
{
    switch(STEP) {
    case 0:
        X(0,-8.0f,4,0); X(1,-8.0f,4,2); X(3,-8.0f,4,4); X(4,-8.0f,4,6); X(5,-8.0f,4,8); STEP=1; break;
    case 1:
        if(!WAIT(5)) {
ready:
            READY();
        } else if(BUTTONS&0x100) { finishAllChildAnimations(task); goto ready; }
        break;
    case 2:
        if(!WAIT(3) && !WAIT(4) && !WAIT(5)) { STEP=3; break; }
        if((HELD&8) && (HELD&4)) { finishAllChildAnimations(task); STEP=3; }
        break;
    case 3:
        if(INPUT(1)) { STEP=10; wshopPlaySound(5); break; }
        if(INPUT(4)) {
            if(W->menuSelection==0) W->menuSelection=3;
            W->menuSelection--;
        } else if(INPUT(5)) {
            W->menuSelection++; if(W->menuSelection==3) W->menuSelection=0;
        } else goto confirm;
        wshopPlaySound(4); HIGHLIGHT(3,0); HIGHLIGHT(4,1); HIGHLIGHT(5,2); break;
confirm:
            if(!(BUTTONS&0x100)) break;
            finishAllChildAnimations(task); wshopReplaceSound(2);
            switch(W->menuSelection) {
            case 0:
                SELECT_BEGIN(); Y(3,100.0f,-1,0); X(4,-260.0f,-1,0); X(5,-260.0f,4,2); W->submenuState=0; STEP=4; break;
            case 1:
                SELECT_BEGIN(); Y(4,100.0f,-1,0); X(3,-260.0f,-1,0); X(5,-260.0f,4,2); W->submenuState=0; STEP=6; break;
            case 2: STEP=10; break;
            }
            break;

    case 4:
        if(!WAIT(1)) { STEP=5; FLAG(3)=0; COMMAND(3,20,0); }
        break;
    case 5: if(lbl_803473BF==0) STATE=6; else STATE=8; STEP=13; break;
    case 6:
        if(!WAIT(1)) { STEP=7; FLAG(4)=0; COMMAND(4,20,0); }
        break;
    case 7: if(lbl_803473BF==0) STATE=7; else STATE=9; STEP=15; break;
    case 10:
        COMMAND(0,21,0); COMMAND(1,21,0); COMMAND(3,20,0); COMMAND(4,20,0); COMMAND(5,20,0); STEP=11; break;
    case 11:
        if(!WAIT(0)) {
            X(0,-260.0f,5,0); X(1,-260.0f,5,2); X(3,-260.0f,5,4); X(4,-260.0f,5,6); X(5,-260.0f,5,8); STEP=12;
        } else if(INPUT(1)) { finishAllChildAnimations(task); STEP=12; }
        break;
    case 12: if(!WAIT(5)) STATE=12; break;
    case 13:
        FLAG(3)=1; COMMAND(3,21,0); STEP=14;
    case 14:
        if(!WAIT(3)) { Y(1,100.0f,5,0); Y(3,148.0f,-1,0); X(4,-8.0f,-1,0); X(5,-8.0f,5,2); STEP=19; }
        break;
    case 15:
        FLAG(4)=1; COMMAND(4,21,0); STEP=16;
    case 16:
        if(!WAIT(4)) { Y(1,100.0f,5,0); Y(4,212.0f,-1,0); X(3,-8.0f,-1,0); X(5,-8.0f,5,2); STEP=19; }
        break;
    case 19: RETURN_READY(); break;
    }
}

const f32 lbl_8034BBA4=0.0f;

#pragma dont_inline reset
