/* UNIT_STATUS: Matching */
#include "game/system/mem_string.h"

void strToLowerInPlace(s8 *text)
{
    if (text == 0) {
        return;
    }
    while (*text != 0) {
        if (*text >= 'A' && *text <= 'Z') {
            *text += 'a' - 'A';
        }
        text++;
    }
}

void memSwapWords(s32 *left, s32 *right, s32 length)
{
    s32 savedLeftWord;
    u32 wordsRemaining = length / 4;
    do {
        savedLeftWord = *left;
        *left++ = *right;
        *right++ = savedLeftWord;
    } while (--wordsRemaining != 0);
}

BOOL memEqual(const void *left, const void *right, u32 length)
{
    if (((u32)left & 3) == 0 && ((u32)right & 3) == 0) {
        while (length >= 4) {
            s32 rightWord;
            s32 leftWord;
            leftWord = *(const s32 *)left;
            left = (const s32 *)left + 1;
            rightWord = *(const s32 *)right;
            right = (const s32 *)right + 1;
            if (leftWord != rightWord) {
                return 0;
            }
            length -= 4;
        }
    }
    if (((u32)left & 1) == 0 && ((u32)right & 1) == 0) {
        while (length >= 2) {
            s16 leftHalfword = *(const s16 *)left;
            s16 rightHalfword = *(const s16 *)right;
            left = (const s16 *)left + 1;
            right = (const s16 *)right + 1;
            if (leftHalfword != rightHalfword) {
                return 0;
            }
            length -= 2;
        }
    }
    while (length >= 1) {
        s8 leftByte = *(const s8 *)left;
        s8 rightByte = *(const s8 *)right;
        left = (const s8 *)left + 1;
        right = (const s8 *)right + 1;
        if (leftByte != rightByte) {
            return 0;
        }
        length--;
    }
    return 1;
}

void *memCopy(void *dest, const void *src, u32 length)
{
    if (((u32)src & 3) == ((u32)dest & 3)) {
        u32 destinationResidue = (u32)dest & 3;
        length -= destinationResidue;
        if (destinationResidue & 1) {
            *(s8 *)dest = *(const s8 *)src;
            src = (const s8 *)src + 1;
            dest = (s8 *)dest + 1;
        }
        if (destinationResidue & 2) {
            *(s16 *)dest = *(const s16 *)src;
            src = (const s16 *)src + 1;
            dest = (s16 *)dest + 1;
        }
        while (length >= 4) {
            *(s32 *)dest = *(const s32 *)src;
            src = (const s32 *)src + 1;
            dest = (s32 *)dest + 1;
            length -= 4;
        }
        if (length & 2) {
            *(s16 *)dest = *(const s16 *)src;
            src = (const s16 *)src + 1;
            dest = (s16 *)dest + 1;
        }
        if (length & 1) {
            *(s8 *)dest = *(const s8 *)src;
            dest = (s8 *)dest + 1;
        }
    } else {
        while (length-- != 0) {
            *(s8 *)dest = *(const s8 *)src;
            src = (const s8 *)src + 1;
            dest = (s8 *)dest + 1;
        }
    }
    return dest;
}

void *memZeroFill(void *dest, u32 length)
{
    u32 remaining = length - ((u32)dest & 3);

    if ((u32)dest & 1) {
        *(s8 *)dest = 0;
        dest = (s8 *)dest + 1;
    }
    if ((u32)dest & 2) {
        *(s16 *)dest = 0;
        dest = (s16 *)dest + 1;
    }
    while (remaining >= 4) {
        *(s32 *)dest = 0;
        dest = (s32 *)dest + 1;
        remaining -= 4;
    }
    if (remaining & 2) {
        *(s16 *)dest = 0;
        dest = (s16 *)dest + 1;
    }
    if (remaining & 1) {
        *(s8 *)dest = 0;
        dest = (s8 *)dest + 1;
    }
    return dest;
}

s32 strCompareIgnoreCase(const s8 *left, const s8 *right)
{
    while (*left != 0 || *right != 0) {
        s32 rightCharacter = *right++;
        s8 leftCharacter = *left++;
        s8 difference;

        rightCharacter = rightCharacter >= 'A' && rightCharacter <= 'Z' ? rightCharacter + ('a' - 'A') : rightCharacter;
        difference = ((s8)leftCharacter >= 'A' && (s8)leftCharacter <= 'Z' ? leftCharacter + ('a' - 'A') : leftCharacter) - rightCharacter;
        if (difference != 0) {
            return difference;
        }
    }
    return 0;
}
