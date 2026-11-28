/* =============================================================================
 * game/options.c: what the player's options leave on a run's score
 *
 * The high-score table is one table for every piloting option (decided
 * 2026-11-28): a run flown with help (Assisted or Steady piloting, game/
 * flight.h) is MARKED with the option's word beside its craft, so a Classic
 * score can be told from a helped one at a glance. The engine (0.15,
 * systems/scores.h) stores a small number with each entry, ScoreEntry.mark,
 * and asks the game for it and for its word through two optional hooks in
 * game/game_info.h:
 *   GAME_SCORE_MARK(world)    the mark of the run that just ended (0: none)
 *   GAME_SCORE_MARK_WORD(n)   the word the table shows for mark n (NULL: none)
 * The mark is the most helpful option flown at any tick of the run
 * (World.piloting_flown): switching to Classic for the last sector does not
 * unmark a run flown on Steady until then.
 * ============================================================================= */

#include "game/world.h"

int skimmer_score_mark(const World *w)
{
    return (int)w->piloting_flown;   /* PILOTING_CLASSIC is 0: no mark */
}

const char *skimmer_score_mark_word(int mark)
{
    /* Mark 0 (Classic) and a number no option has (a hand-edited scores.cfg) show nothing. */
    if (mark <= (int)PILOTING_CLASSIC || mark >= (int)PILOTING_COUNT) return NULL;
    return flight_piloting_name((Piloting)mark);
}
