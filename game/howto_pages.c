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
    { "FLYING", "MOUSE TO LOOK AND AIM. KEYS TO FLY", { 0.3f, 0.9f, 1.0f, 1.0f }, 4, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "MOUSE", "LEFT AND RIGHT TURN. UP AND DOWN MOVE THE AIM. LEFT BUTTON: FIRE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "W A S D", "FLY FORWARD - LEFT - BACK - RIGHT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "SPACE / SHIFT", "CLIMB / DESCEND. DOWN TO 0 THE CRAFT LANDS. E: HEIGHT HOLD OFF" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "NO MOUSE", "ARROWS TURN AND AIM. CTRL FIRES. PAD: STICKS - RT FIRE - A OR LT UP - LB DOWN" },
    } },
    { "THE BLIGHT", "IT SPREADS OVER THE LAND", { 1.0f, 0.2f, 0.35f, 1.0f }, 4, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.2f, 0.35f, 1.0f }, false, "CRIMSON GROUND", "SHOOT IT CLEAN: PUT THE BOX ON IT AND FIRE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.25f, 0.8f, 1.0f }, false, "BLIGHTED TREES", "THEY SPREAD IT BACK. BURN THEM WITH A SHOT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "EACH SECTOR", "ENDS WHEN THE LAND IS CLEAN. THREE SECTORS THEN A NEW WORLD" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.25f, 1.0f }, false, "TOO LATE", "IF IT TAKES TOO MUCH OF THE LAND THE GAME IS LOST" },
    } },
    { "LANDING", "COME DOWN SLOW AND LEVEL", { 1.0f, 0.72f, 0.2f, 1.0f }, 4, {
        { ART_SHIP_A, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "YOUR SHADOW", "IT SHOWS WHERE THE GROUND IS UNDER YOU" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.25f, 1.0f }, false, "SINK AND DRIFT", "RED MEANS TOO FAST TO LAND. THE SEA IS NEVER SAFE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.72f, 0.2f, 1.0f }, false, "AMBER PADS", "ALWAYS SAFE: THE BLIGHT NEVER REACHES THEM. THEY REFUEL YOU" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.2f, 0.35f, 1.0f }, false, "NEVER ON BLIGHT", "TOUCHING DOWN ON IT DESTROYS THE CRAFT" },
    } },
};

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
