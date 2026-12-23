/* The ships captains choose from: naval_ships.h. The figures of a fair duel are the port's own: drawn together from how
 * the game's ships stand to each other, then rounded, with what sets each apart kept. The handicaps come from
 * `tools/naval/rules_test --balance`, which plays every ship against every other. */
#include "naval_ships.h"

#define NONE {NAVAL_NO_WEAPON, 0, 0, 0, 0}

const NavalClass naval_classes[NAVAL_SHIPS] = {
    /* definition, scene, rival there, guest, great, {id, defence, dodge, spirit, gain, hull, {{kind, cost, accuracy, slot, power}...}},
     * handicap */
    {0, "554a", 0, 0, 0, {0, 52, 15, 24, 8, 19000,
     {{NAVAL_CANNON, 4, 88, 0, 104}, {NAVAL_BATTERY, 6, 82, 1, 76},
      {NAVAL_TORPEDO, 7, 66, 2, 165}, {NAVAL_GREAT, 17, 255, 3, 300}}}, 110},
    {2, "550a", 0, 0, 1, {1, 62, 10, 26, 8, 22500,
     {{NAVAL_CANNON, 5, 88, 0, 118}, {NAVAL_BATTERY, 6, 85, 1, 84},
      {NAVAL_TORPEDO, 8, 68, 2, 180}, {NAVAL_GREAT, 20, 95, 3, 380}}}, 95},
    {NAVAL_RIVAL + 0, "554a", 1, 1, 0, {2, 46, 14, 24, 9, 17000,
     {{NAVAL_CANNON, 4, 85, 0, 112}, {NAVAL_BATTERY, 6, 80, 1, 86},
      NONE, NONE}}, 110},
    {NAVAL_RIVAL + 1, "555a", 1, 1, 0, {3, 46, 11, 26, 10, 17000,
     {{NAVAL_CANNON, 4, 80, 0, 106}, {NAVAL_BATTERY, 6, 85, 1, 88},
      NONE, NONE}}, 105},
    {NAVAL_RIVAL + 2, "501a", 1, 1, 0, {4, 44, 13, 22, 8, 16500,
     {{NAVAL_CANNON, 4, 82, 0, 106}, {NAVAL_BATTERY, 6, 88, 1, 90},
      NONE, NONE}}, 107},
    {NAVAL_RIVAL + 3, "556a", 1, 0, 0, {5, 43, 16, 26, 9, 16500,
     {{NAVAL_CANNON, 4, 80, 0, 106}, {NAVAL_BATTERY, 6, 86, 1, 92},
      NONE, NONE}}, 98},
    {NAVAL_RIVAL + 4, "557a", 1, 0, 1, {6, 56, 10, 24, 8, 18000,
     {{NAVAL_CANNON, 4, 78, 0, 112}, {NAVAL_BATTERY, 6, 80, 1, 84},
      {NAVAL_TORPEDO, 9, 56, 2, 205}, NONE}}, 112},
    {NAVAL_RIVAL + 5, "563a", 1, 0, 1, {7, 54, 16, 26, 9, 18000,
     {{NAVAL_CANNON, 4, 78, 0, 110}, {NAVAL_BATTERY, 6, 80, 1, 80},
      {NAVAL_TORPEDO, 9, 58, 2, 198}, NONE}}, 108},
    {NAVAL_RIVAL + 21, "550a", 1, 1, 0, {8, 42, 20, 24, 9, 16000,
     {{NAVAL_CANNON, 4, 86, 0, 108}, {NAVAL_TORPEDO, 7, 66, 1, 176},
      NONE, NONE}}, 115},
    {NAVAL_RIVAL + 22, "559a", 1, 0, 0, {9, 50, 15, 26, 10, 17000,
     {{NAVAL_CANNON, 4, 84, 0, 106}, {NAVAL_TORPEDO, 7, 64, 1, 182},
      NONE, NONE}}, 111},
    {NAVAL_RIVAL + 43, "573a", 1, 1, 0, {10, 60, 12, 22, 8, 18000,
     {{NAVAL_CANNON, 4, 84, 0, 120}, NONE,
      NONE, NONE}}, 111},
    {NAVAL_RIVAL + 11, "507a", 1, 0, 1, {11, 46, 12, 26, 9, 20000,
     {{NAVAL_CANNON, 4, 92, 0, 106}, {NAVAL_BATTERY, 6, 86, 1, 80},
      {NAVAL_TORPEDO, 7, 64, 2, 168}, {NAVAL_GREAT, 18, 85, 3, 330}}}, 102},
    {NAVAL_RIVAL + 12, "509a", 1, 0, 1, {12, 56, 14, 24, 8, 20500,
     {{NAVAL_CANNON, 4, 90, 0, 110}, {NAVAL_BATTERY, 6, 78, 1, 80},
      {NAVAL_TORPEDO, 8, 70, 2, 174}, {NAVAL_GREAT, 17, 255, 3, 300}}}, 101},
    {NAVAL_RIVAL + 9, "520a", 1, 0, 0, {13, 72, 7, 24, 8, 20500,
     {{NAVAL_CANNON, 5, 90, 0, 124}, {NAVAL_BATTERY, 7, 84, 1, 88},
      NONE, NONE}}, 93},
    {NAVAL_RIVAL + 10, "521a", 1, 0, 1, {14, 72, 9, 24, 8, 21000,
     {{NAVAL_CANNON, 5, 90, 0, 124}, {NAVAL_BATTERY, 7, 84, 1, 90},
      {NAVAL_TORPEDO, 9, 68, 2, 196}, NONE}}, 92},
    {NAVAL_RIVAL + 16, "522a", 1, 0, 1, {15, 75, 6, 24, 8, 23000,
     {{NAVAL_CANNON, 5, 84, 0, 122}, {NAVAL_BATTERY, 7, 80, 1, 86},
      {NAVAL_TORPEDO, 9, 66, 2, 198}, {NAVAL_GREAT, 18, 255, 3, 330}}}, 94},
    {NAVAL_RIVAL + 44, "525a", 1, 0, 0, {16, 70, 6, 26, 10, 19500,
     {{NAVAL_CANNON, 5, 82, 0, 114}, {NAVAL_TORPEDO, 8, 74, 1, 186},
      {NAVAL_GREAT, 18, 90, 2, 310}, NONE}}, 92},
    {NAVAL_RIVAL + 17, "530a", 1, 0, 1, {17, 62, 9, 26, 8, 22500,
     {{NAVAL_CANNON, 5, 84, 0, 120}, {NAVAL_BATTERY, 7, 86, 1, 92},
      {NAVAL_TORPEDO, 9, 64, 2, 206}, {NAVAL_GREAT, 21, 95, 3, 390}}}, 91},
    {NAVAL_RIVAL + 6, "567a", 1, 0, 1, {18, 66, 8, 24, 8, 22000,
     {{NAVAL_CANNON, 5, 82, 0, 124}, {NAVAL_BATTERY, 6, 82, 1, 82},
      {NAVAL_TORPEDO, 9, 72, 2, 198}, {NAVAL_GREAT, 20, 72, 3, 370}}}, 96},
    {NAVAL_RIVAL + 7, "566a", 1, 0, 1, {19, 62, 12, 28, 9, 21500,
     {{NAVAL_CANNON, 5, 82, 0, 122}, {NAVAL_BATTERY, 6, 82, 1, 80},
      {NAVAL_TORPEDO, 8, 80, 2, 178}, {NAVAL_GREAT, 19, 74, 3, 350}}}, 87},
    {NAVAL_RIVAL + 8, "544a", 1, 0, 1, {20, 67, 9, 26, 8, 23500,
     {{NAVAL_CANNON, 5, 82, 0, 128}, {NAVAL_BATTERY, 6, 82, 1, 82},
      {NAVAL_TORPEDO, 9, 84, 2, 190}, {NAVAL_GREAT, 21, 68, 3, 380}}}, 88},
    {NAVAL_RIVAL + 18, "545a", 1, 0, 1, {21, 75, 4, 24, 8, 26000,
     {{NAVAL_CANNON, 5, 80, 0, 122}, {NAVAL_BATTERY, 7, 80, 1, 92},
      NONE, NONE}}, 86},
};

/* The story's free battles, whose scripts ask for nothing but the two ships: one for the Little Jack and one for the
 * Delphinus under the same sky, for their cameras stand nearer or farther. */
int naval_arena(int sky, int great)
{
    static const short scene[NAVAL_SKIES][2] = {{554, 553}, {559, 565}, {567, 567}};

    return scene[(unsigned)sky % NAVAL_SKIES][great != 0];
}

void naval_fair_ship(int id, NavalShip *ship)
{
    int i;

    if (id < 0 || id >= NAVAL_SHIPS) id = 0;
    *ship = naval_classes[id].fair;
    for (i = 0; i < NAVAL_WEAPONS; i++)
        ship->weapon[i].power = (int16_t)((ship->weapon[i].power * naval_classes[id].handicap + 50) / 100);
}
