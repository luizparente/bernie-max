#include "world/game_stage_clear.h"

#include "core/config.h"
#include "core/tuning.h"
#include "world/game_dark_hole.h"
#include "world/game_sledge_off.h"

static int ticks_of(float seconds)
{
    return (int)(seconds * (float)TICKS_PER_SECOND + 0.5f);
}

void game_finish_stage(Game *game)
{
    if (game->clear_ticks == 0) {
        game->clear_ticks = 1;
        game->clear_pos = game->player.body.pos;
        game->clear_claire_pos = game->claire.player.body.pos;
    }
}

bool game_stage_cleared(const Game *game)
{
    return game->clear_ticks > 0;
}

/* How long the finish lasts: a ride off on the wreck's sledge, or a fall through the Halls' floor, takes longer than a hop for joy. */
static int total_ticks(const Game *game)
{
    if (game_ends_in_dark_hole(game)) {
        return ticks_of(DARK_HOLE_SECONDS);
    }
    return ticks_of(game_leaves_by_sledge(game) ? SLEDGE_OFF_SECONDS : STAGE_CLEAR_SECONDS);
}

void game_end_stage_now(Game *game)
{
    game->clear_ticks = total_ticks(game);
}

bool game_stage_over(const Game *game)
{
    return game->clear_ticks >= total_ticks(game);
}

float game_stage_fade(const Game *game)
{
    const int total = total_ticks(game);
    const int fade = ticks_of(STAGE_CLEAR_FADE_SECONDS);
    if (game->clear_ticks <= total - fade) {
        return 0.0f;
    }
    const float u = (float)(game->clear_ticks - (total - fade)) / (float)fade;
    return u > 1.0f ? 1.0f : u;
}

Input game_clear_input(const Game *game)
{
    Input input = { 0, 0, 0 };
    if (game_leaves_by_sledge(game) || game_ends_in_dark_hole(game) || game->finale.kind != FINALE_NONE) {
        return input;                                   /* they have somewhere to be: no hops for joy (game_sledge_off.h) */
    }
    const int since = game->clear_ticks - ticks_of(STAGE_CLEAR_CHEER_DELAY);
    if (since < 0) {
        return input;
    }
    const int phase = since % ticks_of(STAGE_CLEAR_CHEER_PERIOD);
    if (phase < ticks_of(STAGE_CLEAR_CHEER_HOLD)) {
        input.held = BUTTON_JUMP;
    }
    if (phase == 0) {
        input.pressed = BUTTON_JUMP;
    }
    return input;
}
