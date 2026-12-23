/* The ships captains choose from: naval_ships.h. The figures of a fair duel are the port's own: drawn together from how
 * the game's ships stand to each other, then rounded, with what sets each apart kept. The handicaps come from
 * `tools/naval/rules_test --balance`, which plays every ship against every other. */
#include "naval_ships.h"

#define NONE {0, 0, 0, 0}

const NavalClass naval_classes[NAVAL_SHIPS] = {
    /* definition, scene, rival there, guest, great, hull, defence, dodge, shield, spirit, gain, magic, {red, purple, blue, yellow},
     * {{power, accuracy, cost, slot} of its cannon, battery, torpedo and great cannon}, handicap */
    {0, "554a", 0, 0, 0, 19000, 52, 15, 48, 24, 8, 2, {100, 100, 100, 100},
     {{104, 88, 4, 0}, {80, 82, 3, 1}, {165, 66, 7, 2}, {300, 255, 17, 3}}, 103},
    {2, "550a", 0, 0, 1, 22500, 62, 10, 54, 26, 8, 2, {100, 100, 100, 100},
     {{118, 88, 5, 0}, {88, 85, 3, 1}, {180, 68, 8, 2}, {380, 255, 20, 3}}, 89},
    {NAVAL_RIVAL + 0, "554a", 1, 1, 0, 17000, 46, 14, 40, 24, 9, 0, {100, 100, 100, 85},
     {{112, 85, 4, 0}, {91, 80, 3, 1}, NONE, NONE}, 115},
    {NAVAL_RIVAL + 1, "555a", 1, 1, 0, 17000, 46, 11, 54, 26, 10, 10, {95, 100, 100, 90},
     {{106, 80, 4, 0}, {93, 85, 3, 1}, NONE, NONE}, 109},
    {NAVAL_RIVAL + 2, "501a", 1, 1, 0, 16500, 44, 13, 40, 22, 8, 0, {100, 100, 100, 85},
     {{106, 82, 4, 0}, {95, 88, 3, 1}, NONE, NONE}, 117},
    {NAVAL_RIVAL + 3, "556a", 1, 0, 0, 16500, 43, 16, 60, 26, 9, 12, {75, 100, 100, 75},
     {{106, 80, 4, 0}, {96, 86, 3, 1}, NONE, NONE}, 106},
    {NAVAL_RIVAL + 4, "557a", 1, 0, 1, 18000, 56, 10, 50, 24, 8, 4, {75, 95, 100, 75},
     {{112, 78, 4, 0}, {88, 80, 3, 1}, {205, 56, 9, 2}, NONE}, 116},
    {NAVAL_RIVAL + 5, "563a", 1, 0, 1, 18000, 54, 16, 62, 26, 9, 15, {75, 75, 100, 65},
     {{110, 78, 4, 0}, {84, 80, 3, 1}, {198, 58, 9, 2}, NONE}, 113},
    {NAVAL_RIVAL + 21, "550a", 1, 1, 0, 16000, 42, 20, 38, 24, 9, 0, {100, 100, 100, 130},
     {{108, 86, 4, 0}, NONE, {176, 66, 7, 1}, NONE}, 133},
    {NAVAL_RIVAL + 22, "559a", 1, 0, 0, 17000, 50, 15, 58, 26, 10, 10, {95, 95, 95, 95},
     {{106, 84, 4, 0}, NONE, {182, 64, 7, 1}, NONE}, 124},
    {NAVAL_RIVAL + 43, "573a", 1, 1, 0, 18000, 60, 12, 46, 22, 8, 0, {65, 65, 65, 65},
     {{120, 84, 4, 0}, NONE, NONE, NONE}, 102},
    {NAVAL_RIVAL + 11, "507a", 1, 0, 1, 20000, 46, 12, 52, 26, 9, 8, {75, 75, 95, 65},
     {{106, 92, 4, 0}, {84, 86, 3, 1}, {168, 64, 7, 2}, NONE}, 101},
    {NAVAL_RIVAL + 12, "509a", 1, 0, 1, 20500, 56, 14, 54, 24, 8, 8, {100, 100, 130, 75},
     {{110, 90, 4, 0}, {84, 78, 3, 1}, {174, 70, 8, 2}, {300, 255, 17, 3}}, 92},
    {NAVAL_RIVAL + 9, "520a", 1, 0, 0, 20500, 72, 7, 58, 24, 8, 2, {95, 95, 100, 90},
     {{124, 90, 5, 0}, {103, 84, 4, 1}, NONE, NONE}, 91},
    {NAVAL_RIVAL + 10, "521a", 1, 0, 1, 21000, 72, 9, 58, 24, 8, 4, {90, 90, 100, 85},
     {{124, 90, 5, 0}, {105, 84, 4, 1}, {196, 68, 9, 2}, NONE}, 88},
    {NAVAL_RIVAL + 16, "522a", 1, 0, 1, 23000, 75, 6, 58, 24, 8, 6, {75, 75, 95, 65},
     {{122, 84, 5, 0}, {100, 80, 4, 1}, {198, 66, 9, 2}, {330, 255, 18, 3}}, 85},
    {NAVAL_RIVAL + 44, "525a", 1, 0, 0, 19500, 70, 6, 64, 26, 10, 15, {85, 85, 85, 85},
     {{114, 82, 5, 0}, NONE, {186, 74, 8, 1}, NONE}, 93},
    {NAVAL_RIVAL + 17, "530a", 1, 0, 1, 22500, 62, 9, 56, 26, 8, 6, {100, 90, 105, 105},
     {{120, 84, 5, 0}, {108, 86, 4, 1}, {206, 64, 9, 2}, {390, 255, 21, 3}}, 88},
    {NAVAL_RIVAL + 6, "567a", 1, 0, 1, 22000, 66, 8, 56, 24, 8, 0, {90, 90, 90, 70},
     {{124, 82, 5, 0}, {86, 82, 3, 1}, {198, 72, 9, 2}, NONE}, 92},
    {NAVAL_RIVAL + 7, "566a", 1, 0, 1, 21500, 62, 12, 66, 28, 9, 15, {75, 70, 80, 65},
     {{122, 82, 5, 0}, {84, 82, 3, 1}, {178, 80, 8, 2}, NONE}, 85},
    {NAVAL_RIVAL + 8, "544a", 1, 0, 1, 23500, 67, 9, 64, 26, 8, 8, {75, 65, 75, 75},
     {{128, 82, 5, 0}, {86, 82, 3, 1}, {190, 84, 9, 2}, NONE}, 80},
    {NAVAL_RIVAL + 18, "545a", 1, 0, 1, 26000, 75, 4, 62, 24, 8, 8, {100, 100, 100, 65},
     {{122, 80, 5, 0}, {108, 80, 4, 1}, NONE, {365, 255, 22, 3}}, 82},
};

/* The story's free battles, whose scripts ask for nothing but the two ships: one for the Little Jack and one for the
 * Delphinus under the same sky, for their cameras stand nearer or farther. */
int naval_arena(int sky, int great)
{
    static const short scene[NAVAL_SKIES][2] = {{554, 553}, {559, 565}, {567, 567}};

    return scene[(unsigned)sky % NAVAL_SKIES][great != 0];
}
