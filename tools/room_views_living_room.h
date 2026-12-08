/* The views the room's screenshots show (see render_shots.c): name, camera x, Bernie's x and y (his feet), ticks run before the shot. */
static const RoomView k_views_living_room[] = {
    { "35_room_a_window", 0.0f, 88.0f, 192.0f, 4 },
    { "35_room_b_sofa", 130.0f, 260.0f, 160.0f, 4 },
    { "35_room_c_tree", 250.0f, 344.0f, 160.0f, 4 },
    { "35_room_d_table", 380.0f, 552.0f, 144.0f, 4 },
    { "35_room_e_door", 544.0f, 800.0f, 192.0f, 4 },
    /* The tree's lights and the star's glow at three moments, 0.8 s apart: they blink and change colour. */
    { "35_room_f_lights_1", 250.0f, 344.0f, 160.0f, 50 },
    { "35_room_f_lights_2", 250.0f, 344.0f, 160.0f, 50 },
    { "35_room_f_lights_3", 250.0f, 344.0f, 160.0f, 50 },
};
