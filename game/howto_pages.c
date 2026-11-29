/* =============================================================================
 * game/howto_pages.c: the words of HOW TO PLAY for the game
 *
 * The screen itself is the engine's (states/howto.c); the pages are the game's.
 * The words may only use the characters the vector font has (A-Z 0-9 - + .
 * : ! < > / % and space: no commas, brackets or apostrophes); a test checks
 * that.
 * ============================================================================= */

#include "states/howto.h"

/* 'static const': one table, built into the program, never changed. */
static const HowtoPage PAGES[] = {
    { "FLYING", "MOUSE TO LOOK AND AIM. KEYS TO FLY", { 0.3f, 0.9f, 1.0f, 1.0f }, 5, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "MOUSE", "LEFT / RIGHT TURN. UP / DOWN MOVE THE AIM. LEFT BUTTON FIRES" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "W A S D", "FLY FORWARD - LEFT - BACK - RIGHT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "SPACE / SHIFT", "CLIMB / DESCEND. AT 0 IT LANDS. E: HEIGHT HOLD ON / OFF" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "NO MOUSE", "ARROWS TURN AND AIM. CTRL FIRES. PAD: STICKS - RT - A - LB" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 1.0f, 0.7f, 1.0f }, false, "PILOTING", "SETTINGS. STEADY LEVELS ITSELF WHEN YOU LET GO" },
    } },
    { "THE BLIGHT", "IT SPREADS OVER THE LAND", { 1.0f, 0.2f, 0.35f, 1.0f }, 4, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.2f, 0.35f, 1.0f }, false, "CRIMSON GROUND", "SHOOT IT CLEAN: PUT THE BOX ON IT AND FIRE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.25f, 0.8f, 1.0f }, false, "BLIGHTED TREES", "THEY SPREAD IT BACK. BURN THEM WITH A SHOT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "EACH SECTOR", "ENDS WHEN THE LAND IS CLEAN. THREE SECTORS THEN A NEW WORLD" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.25f, 1.0f }, false, "TOO LATE", "IF IT TAKES TOO MUCH OF THE LAND THE GAME IS LOST" },
    } },
    { "WEAPONS", "FIVE ON THE RACK. AMMO AND UPGRADES IN CRATES", { 1.0f, 0.75f, 0.2f, 1.0f }, 5, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "1 TO 5 / WHEEL", "CHOOSE A WEAPON. TAB OR RIGHT BUTTON: THE NEXT ONE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.75f, 0.2f, 1.0f }, false, "SCATTER", "SPRAYS A PATCH. THE PULSE NEVER RUNS OUT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.45f, 0.15f, 1.0f }, false, "LANCE / MORTAR", "A STRAIGHT BEAM. A SHELL THAT CLEANS A WIDE CIRCLE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.9f, 1.0f }, false, "SEEKER", "MISSILES THAT FIND THE LOCKED TARGET" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "CRATES", "FLY OVER THEM. AMMO FROM SEEDERS. UPGRADES FROM HUNTERS" },
    } },
    { "ENEMIES", "THE BLIGHT HAS CRAFT OF ITS OWN", { 1.0f, 0.25f, 0.2f, 1.0f }, 5, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.15f, 0.4f, 1.0f }, false, "SEEDERS", "THEY PLANT NEW BLIGHT. DOWN THEM ALL TO END A SECTOR" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.4f, 0.15f, 1.0f }, false, "HUNTERS", "THEY COME IN AND FIRE BOLTS. KEEP MOVING TO SLIP THEM" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.72f, 0.2f, 1.0f }, false, "TARGET LOCK", "KEEP AN ENEMY IN THE BRACKETS UNTIL LOCK. THEN FIRE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "LEAD SIGHT", "PUT THE CROSS IN THE RING. SETTINGS: TARGET LOCK" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.85f, 1.0f }, false, "GUARDIANS", "ONE ENDS EACH WORLD. BRING IT DOWN TO GO ON" },
    } },
    { "ON THE GROUND", "WHAT THE BLIGHT RAISES AND WHAT YOU DEFEND", { 0.3f, 0.95f, 0.85f, 1.0f }, 4, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.15f, 0.45f, 1.0f }, false, "GROWTHS", "SPIRES OF THICK BLIGHT. THEY LAUNCH SEEDERS. BURN THEM" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.95f, 0.85f, 1.0f }, false, "SITES", "DEFEND THEM. LOSE THEM ALL AND THE GAME ENDS" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.42f, 0.12f, 1.0f }, false, "FLAK", "TURRETS FIRE AT A LOW CRAFT. FLY HIGH OR SHOOT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.45f, 0.15f, 1.0f }, false, "A FEW HITS", "PUT THE BOX ON THEIR FOOT. THE MORTAR HITS HARDEST" },
    } },
    { "LANDING", "COME DOWN SLOW AND LEVEL", { 1.0f, 0.72f, 0.2f, 1.0f }, 4, {
        { ART_SHIP_A, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "YOUR SHADOW", "IT SHOWS WHERE THE GROUND IS UNDER YOU" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.25f, 1.0f }, false, "SINK AND DRIFT", "RED MEANS TOO FAST TO LAND. THE SEA IS NEVER SAFE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.72f, 0.2f, 1.0f }, false, "AMBER PADS", "ALWAYS SAFE: THE BLIGHT NEVER REACHES THEM. THEY REFUEL YOU" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.2f, 0.35f, 1.0f }, false, "NEVER ON BLIGHT", "TOUCHING DOWN ON IT DESTROYS THE CRAFT" },
    } },
    { "CAMPAIGN", "TEN MISSIONS ACROSS THE FIVE WORLDS", { 1.0f, 0.3f, 0.85f, 1.0f }, 4, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "THE BRIEFING", "UP / DOWN CHOOSE AN OPEN MISSION. FIRE FLIES IT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.72f, 0.2f, 1.0f }, false, "THE GOAL", "UNDER THE SCORE. AN ARROW POINTS TO ITS PAD" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 1.0f, 0.7f, 1.0f }, false, "WON", "THE NEXT MISSION OPENS. YOUR BEST SCORE IS KEPT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.25f, 1.0f }, false, "FAILED", "TIME OR PLACE LOST. FIRE: TO THE BRIEFING" },
    } },
};

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
