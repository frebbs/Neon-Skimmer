/* =============================================================================
 * game/howto_pages.c: the words of HOW TO PLAY for the game
 *
 * The screen itself is the engine's (states/howto.c); the pages are the game's.
 * The words may only use the characters the vector font has (A-Z 0-9 - + .
 * : ! < > / % and space: no commas, brackets or apostrophes); a test checks
 * that. For the flight prototype the pages say what there is so far.
 * ============================================================================= */

#include "states/howto.h"

/* 'static const': one table, built into the program, never changed. */
static const HowtoPage PAGES[] = {
    { "FLYING", "THE MOUSE FLIES THE CRAFT", { 0.3f, 0.9f, 1.0f, 1.0f }, 4, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "MOVE THE MOUSE", "THE CRAFT LEANS THAT WAY: FURTHER FROM THE MIDDLE LEANS MORE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "LEFT BUTTON", "FULL THRUST ALONG THE LEAN. MIDDLE BUTTON: GENTLE THRUST" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "PAD OR KEYS", "STICK OR ARROWS LEAN. A OR SPACE: THRUST. SHIFT: GENTLE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "ESC", "PAUSE" },
    } },
    { "LANDING", "COME DOWN SLOW AND LEVEL", { 1.0f, 0.35f, 0.85f, 1.0f }, 4, {
        { ART_SHIP_A, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "YOUR SHADOW", "IT SHOWS WHERE THE GROUND IS UNDER YOU" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.25f, 1.0f }, false, "SINK AND DRIFT", "RED MEANS TOO FAST TO LAND. THE SEA IS NEVER SAFE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.72f, 0.2f, 1.0f }, false, "HOME PAD", "LAND ON THE AMBER SQUARE TO REFUEL" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.12f, 0.3f, 1.0f, 1.0f }, false, "THE WORLD", "FLY OFF ONE EDGE AND COME BACK ON THE OTHER" },
    } },
};

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
