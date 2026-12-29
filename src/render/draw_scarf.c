/*
 * draw_scarf.[ch] - Bernie's scarf (and the snowmen's) as a chain of striped
 *   nodes.
 */
#include "render/draw_scarf.h"

#include "render/draw_util.h"
#include "render/paint.h"

void draw_scarf_chain(SDL_Renderer *renderer, const ScarfNode *nodes,
                      int count, int origin_x, uint32_t outline,
                      const uint32_t stripe[2],
                      const uint32_t stripe_shade[2])
{
    /* Outlines first, so a link never paints over its neighbour's colour. */
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(outline),
                           (Uint8)rgb_g(outline), (Uint8)rgb_b(outline), 255);
    for (int i = 1; i < count; i++) {
        const SDL_Rect box = { origin_x + to_pixel(nodes[i].pos.x) - 2,
                               to_pixel(nodes[i].pos.y) - 2, 4, 4 };
        SDL_RenderFillRect(renderer, &box);
    }
    for (int i = count - 1; i >= 1; i--) {
        const int x = origin_x + to_pixel(nodes[i].pos.x) - 1;
        const int y = to_pixel(nodes[i].pos.y) - 1;
        const int colour = i % 2;
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(stripe[colour]),
                               (Uint8)rgb_g(stripe[colour]),
                               (Uint8)rgb_b(stripe[colour]), 255);
        const SDL_Rect fill = { x, y, 2, 2 };
        SDL_RenderFillRect(renderer, &fill);
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(stripe_shade[colour]),
                               (Uint8)rgb_g(stripe_shade[colour]),
                               (Uint8)rgb_b(stripe_shade[colour]), 255);
        const SDL_Rect shade = { x + 1, y + 1, 1, 1 };    /* away from the moon */
        SDL_RenderFillRect(renderer, &shade);
    }

    /* Frayed fringe at the end: three short threads fanned out along the last
     * link's direction, in the colour of the stripe it would have been. */
    if (count >= 3) {
        const float dx = nodes[count - 1].pos.x - nodes[count - 2].pos.x;
        const float dy = nodes[count - 1].pos.y - nodes[count - 2].pos.y;
        const float len = sqrtf(dx * dx + dy * dy);
        if (len > 0.001f) {
            const float ux = dx / len;
            const float uy = dy / len;
            const int colour = count % 2;
            for (int k = -1; k <= 1; k++) {
                const float fx = nodes[count - 1].pos.x + ux * 2.4f - uy * (float)k * 1.1f;
                const float fy = nodes[count - 1].pos.y + uy * 2.4f + ux * (float)k * 1.1f;
                const uint32_t c = k == 0 ? stripe[colour] : stripe_shade[colour];
                SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(c), (Uint8)rgb_g(c),
                                       (Uint8)rgb_b(c), 255);
                const SDL_Rect thread = { origin_x + to_pixel(fx) - 1 + (ux > 0.5f ? 1 : 0),
                                          to_pixel(fy) - 1 + (uy > 0.5f ? 1 : 0), 1, 1 };
                SDL_RenderFillRect(renderer, &thread);
            }
        }
    }
}

void draw_scarf(SDL_Renderer *renderer, const BernieAnim *anim,
                const Outfit *outfit, int origin_x, int nodes)
{
    const Garment *scarf = outfit_garment(OUTFIT_SCARF, outfit->worn[OUTFIT_SCARF]);
    const uint32_t stripe[2] = { 0xf4eef4, scarf->tones[0] };
    const uint32_t stripe_shade[2] = { 0xb9bfe0, scarf->tones[1] };
    draw_scarf_chain(renderer, anim->scarf, nodes, origin_x, 0x2a1022, stripe,
                     stripe_shade);
}
