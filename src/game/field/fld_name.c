#include "game/field/fld_name.h"

extern fldNameEntry lbl_802E38B8[36];
extern fldNamePanel lbl_802E389C;
extern fldNameCamera lbl_803119E0;
extern fldNameInput *lbl_80311A60[];
extern u32 lbl_80310B3C[];
extern s32 lbl_8034757C, lbl_80347444, lbl_80346DAC;
fldNameLabelDisplayState fldNameLabelState;
f32 fldNameActivationRadius;
void njSubVector(fldNameVector *, const fldNameVector *);
f32 njScalor(const fldNameVector *);
f64 __fabs(f64);
u32 vecGetYawAngle(f32, f32);
u32 vecGetPitchAngle(const fldNameVector *);
void scptStartActorEvent(s32);
void njPushMatrixEx(void);
void fn_80286EE8(void);
void fn_8028B498(void);
void njProjectScreen(void *, const fldNameVector *, f32 *);
void njPopMatrixEx(void);
void spriteDrawImageQuadsFineDepthDefaultTexture(fldNamePanel *, f32, f32, f32, f32, s32, s32, s32);
f32 textGetPriority(void);
void textSetPriority(f32);
void textPushColor(void);
void textSetColor(u32);
struct textEntry;
struct textEntry *textPrintf(s16, s16, const char *, ...);
void textPopColor(s32);

/* NON_MATCHING: fldNameUpdateInteraction - pass 1: table-search unrolling and state/labelFlagIndex register allocation differ; all 36 entries and ordered/unordered distance/fade tests reviewed. */
s32 fldNameUpdateInteraction(fldNameActorWork *actor)
{
    fldNameVector cameraToActor, cameraPosition;
    fldNameEntry *entry;
    s32 entryIndex, entryFound, activated = 0;
    u32 labelFlagIndex;
    if (lbl_80310B3C[0x84 / 4] & 0x80000000) return 0;
    entryFound = 0;
    for (entryIndex = 0; entryIndex < 36; entryIndex++) {
        if ((s32)actor->actorId == lbl_802E38B8[entryIndex].actorId) { entryFound = 1; break; }
    }
    if (!entryFound) return 0;
    fldNameActivationRadius = 175.0f;
    entry = lbl_802E38B8;
    for (entryIndex = 0; entryIndex < 36; entryIndex++, entry++) {
        if ((s32)actor->actorId == entry->actorId) break;
    }
    fldNameActivationRadius = entryIndex < 36 ? lbl_802E38B8[entryIndex].activationRadius : 0.0f;
    cameraToActor = actor->position;
    cameraPosition = lbl_803119E0.position;
    njSubVector(&cameraToActor, &cameraPosition);
    if (!(njScalor(&cameraToActor) < fldNameActivationRadius)) {
        fldNameLabelState.fadeDirection = -1;
        fldNameLabelState.visibilityMode = 2;
    } else if (cameraIsActorWithinViewAngles(&lbl_803119E0, actor) == 0) {
        fldNameLabelState.fadeDirection = -1;
        fldNameLabelState.visibilityMode = 2;
    } else {
        fldNameLabelState.fadeDirection = 1;
        fldNameLabelState.visibilityMode = 1;
        if ((lbl_80311A60[lbl_8034757C]->buttons & 0x100) && lbl_80347444 == 0) {
            scptStartActorEvent(actor->actorId);
            lbl_80347444 = 1;
            activated = 1;
        }
    }
    entry = lbl_802E38B8;
    for (entryIndex = 0; entryIndex < 36; entryIndex++, entry++) {
        if ((s32)actor->actorId == entry->actorId) {
            labelFlagIndex = lbl_802E38B8[entryIndex].labelFlagIndex;
            if ((lbl_80310B3C[labelFlagIndex >> 5] & (1U << (labelFlagIndex & 31))) != 0) break;
            return activated;
        }
    }
    if (entryIndex == 36) return activated;
    fldNameUpdateLabelPositionAndFade(&fldNameLabelState, actor);
    /* [V] cror(eq,gt,eq) compares 0 >= labelAlpha; unordered falls through. */
    if (!(0.0f >= actor->labelAlpha) && lbl_80346DAC != 1) {
        lbl_80346DAC = 1;
        lbl_80310B3C[0x88 / 4] |= 0x80;
        fldNameDrawLabel(&fldNameLabelState, actor);
    }
    return activated;
}

/* NON_MATCHING: fldNameDrawLabel - Table iteration and render-state temporaries change register allocation and scheduling. */
void fldNameDrawLabel(fldNameLabelDisplayState *labelState, fldNameActorWork *actor)
{
    fldNamePanel *panel = &lbl_802E389C;
    fldNameEntry *entry;
    const char *text;
    f32 savedPriority, x, y;
    s32 entryIndex;
    panel->x = labelState->screenX;
    spriteDrawImageQuadsFineDepthDefaultTexture(panel, -1.3f, 0.0f, 1.0f, actor->labelAlpha, 0, 0, 1);
    savedPriority = textGetPriority();
    textSetPriority(-1.2989999f);
    textPushColor();
    textSetColor(0x201008 | ((u32)(s32)(255.0f * actor->labelAlpha) << 24));
    x = 8.0f + panel->x;
    y = 7.0f + lbl_802E389C.y;
    entry = lbl_802E38B8;
    text = 0;
    for (entryIndex = 0; entryIndex < 36; entryIndex++, entry++) {
        if ((s32)actor->actorId == entry->actorId) { text = lbl_802E38B8[entryIndex].text; break; }
    }
    textPrintf((s16)x, (s16)y, text);
    textPopColor(1);
    textSetPriority(savedPriority);
}

/* NON_MATCHING: fldNameUpdateLabelPositionAndFade - pass 1: typed position copies and projection temporaries change scheduling; signed-byte fade and NaN-preserving clamps reviewed. */
void fldNameUpdateLabelPositionAndFade(fldNameLabelDisplayState *labelState, fldNameActorWork *actor)
{
    fldNameVector position;
    f32 screenPosition[2];
    f32 clampValue;
    position = actor->position;
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njProjectScreen(0, &position, screenPosition);
    njPopMatrixEx();
    labelState->screenX = screenPosition[0] - 104.0f;
    clampValue = labelState->screenX;
    if (clampValue > 430.0f) labelState->screenX = 430.0f;
    else if (clampValue < 0.0f) labelState->screenX = 0.0f;
    labelState->screenY = 0.0f;
    actor->labelAlpha += (f32)labelState->fadeDirection / 15.0f;
    clampValue = actor->labelAlpha;
    if (clampValue > 1.0f) actor->labelAlpha = 1.0f;
    else if (clampValue < 0.0f) actor->labelAlpha = 0.0f;
}

/* NON_MATCHING: cameraIsActorWithinViewAngles - pass 1: typed vector copies and angle temporaries alter stack/register scheduling; both callees return narrowed 16-bit angles, proving casts bounded. */
s32 cameraIsActorWithinViewAngles(fldNameCamera *camera, fldNameActorWork *actor)
{
    fldNameVector cameraToActor, cameraPosition, cameraForward, pitchVector;
    u32 targetAngle;
    s32 angleDifference;
    f32 absoluteAngleDifference;
    cameraToActor = actor->position;
    cameraPosition = camera->position;
    njSubVector(&cameraToActor, &cameraPosition);
    pitchVector = cameraToActor;
    cameraForward = camera->forward;
    targetAngle = vecGetYawAngle(cameraToActor.x, cameraToActor.z);
    /* [V] Both angle callees end in clrlwi 16: differences fit +/-65535. */
    angleDifference = (s32)vecGetYawAngle(cameraForward.x, cameraForward.z) - (s32)targetAngle;
    absoluteAngleDifference = (f32)__fabs((f32)angleDifference);
    angleDifference = (s32)absoluteAngleDifference;
    if ((angleDifference < 0 || angleDifference > 0x18E4) &&
        (angleDifference < 0xE71B || angleDifference > 0xFFFF)) return 0;
    targetAngle = vecGetPitchAngle(&pitchVector);
    angleDifference = (s32)vecGetPitchAngle(&cameraForward) - (s32)targetAngle;
    absoluteAngleDifference = (f32)__fabs((f32)angleDifference);
    angleDifference = (s32)absoluteAngleDifference;
    if ((angleDifference >= 0 && angleDifference <= 0x18E4) ||
        (angleDifference >= 0xE71B && angleDifference <= 0xFFFF)) return 1;
    return 0;
}
