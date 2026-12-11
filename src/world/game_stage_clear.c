#include "world/game_stage_clear.h"

#include "core/config.h"
#include "core/tuning.h"

static int ticks_of(float seconds)
{
    return (int)(seconds * (float)TICKS_PER_SECOND + 0.5f);
}

void game_finish_stage(Game *game)
{
    if (game->clear_ticks == 0) {
        game->clear_ticks = 1;
        game->clear_pos = game->player.body.pos;
    }
}

bool game_stage_cleared(const Game *game)
{
    return game->clear_ticks > 0;
}

bool game_stage_over(const Game *game)
{
    return game->clear_ticks >= ticks_of(STAGE_CLEAR_SECONDS);
}

float game_stage_fade(const Game *game)
{
    const int total = ticks_of(STAGE_CLEAR_SECONDS);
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
