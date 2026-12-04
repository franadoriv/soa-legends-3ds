#ifndef GAME_SHOP_WSHOP_SELECTION_H
#define GAME_SHOP_WSHOP_SELECTION_H

#include "game/shop/wshop_buy.h"

/* [V] Complete callbacks read full controller words at0/8 and write the
 * animation byte40. [I] Names and historical declarations are unknown. */
typedef struct WshopChoiceInput { u32 heldButtons,invertedButtons,pressedButtons; } WshopChoiceInput;
typedef union WshopChoiceAnimation {
    WshopMenuAnimation prefix;
    struct { u8 unk0[0x40]; u8 fadeEnabled,unk41[0x2B]; } fields;
} WshopChoiceAnimation;

#ifdef __MWERKS__
typedef char WshopChoiceInputSize[sizeof(WshopChoiceInput)==0xC?1:-1];
typedef char WshopChoiceAnimationSize[sizeof(WshopChoiceAnimation)==0x6C?1:-1];
#endif

void wshopDiscoverySelectUpdate(UnkTask *),wshopBuySellSelectUpdate(UnkTask *);

#endif
