/* The views the room's screenshots show (see render_shots.c): name, camera x, Bernie's x and y (his feet), ticks run before the shot.
 * The room (320 px) is narrower than the screen, so the camera centres it: -(480 - 320) / 2. */
static const RoomView k_views_upper_staircase[] = {
    { "37_upper_staircase_a_start", -80.0f, 56.0f, 192.0f, 4 },
    { "37_upper_staircase_b_door", -80.0f, 190.0f, 192.0f, 4 },
    { "37_upper_staircase_c_end", -80.0f, 300.0f, 192.0f, 4 },
    /* The pendants' bulbs at two moments (they blink softly). */
    { "37_upper_staircase_d_lights_1", -80.0f, 150.0f, 192.0f, 50 },
    { "37_upper_staircase_d_lights_2", -80.0f, 150.0f, 192.0f, 50 },
};
