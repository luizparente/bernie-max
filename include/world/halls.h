/*
 * halls.h - All that the Snow Queen's Halls adds to a game (Game.halls): its layout, creatures, furniture and machines. Empty and not present in every other stage. The rules are game_halls.h. No SDL.
 */
#ifndef BERNIE_HALLS_H
#define BERNIE_HALLS_H

#include <stdbool.h>

#include "core/geometry.h"
#include "npc/courtier.h"
#include "npc/glass_sentinel.h"
#include "npc/prism_sprite.h"
#include "world/halls_layout.h"
#include "world/halls_props.h"
#include "world/portcullis.h"

#define MAX_HALLS_LINKS    16
#define MAX_HALLS_SWEEPS   12
#define MAX_HALLS_BEAMS    32
#define MAX_HALLS_SOCKETS  8
#define MAX_HALLS_PANELS   6
#define MAX_HALLS_EVENTS   24
#define HALLS_FAIRIES      5

/* A prop that rides a moving platform (a chandelier, a crystal platform, a glass lift). */
typedef struct HallsLink {
    int prop;
    int mover;
} HallsLink;

/* A low chandelier that swings across the way. */
typedef struct HallsSweep {
    int prop;
    float phase;            /* seconds into HALLS_SWEEP_PERIOD */
} HallsSweep;

/* A fixed prism beam from the vault: it only shines (decoration) or it pulses, and a pulsing one shoves him. */
typedef struct HallsBeam {
    float x, y;             /* where it starts */
    float angle;            /* radians from level, + down: straight down is a quarter turn */
    int length;             /* px */
    bool pulsing;
    float phase;            /* seconds into its on-and-off */
} HallsBeam;

typedef enum HallsOpens {
    HOPEN_BRIDGE,           /* a bridge of light: its one-way tiles are laid */
    HOPEN_GATE              /* a sliding panel: held open */
} HallsOpens;

typedef struct HallsSocket {
    int prop;               /* the HPROP_SOCKET */
    HallsOpens opens;
    int col, row, cols;     /* a bridge's tiles... */
    int col2, row2, cols2;  /* ...and its second span (a step up to it); 0 cols for none */
    int bridge, bridge2;    /* the HPROP_BRIDGE props over them (-1 none) */
    int panel;              /* a gate's: which panel */
    bool lit;
} HallsSocket;

typedef struct HallsPanel {
    int prop;               /* the HPROP_SLIDING_PANEL over bars `bars.items[i]` */
    int lever;              /* its HPROP_LEVER */
} HallsPanel;

typedef enum HallsEventKind {
    HEV_PANEL_WARN,         /* a panel shimmers and chimes */
    HEV_PANEL_SLAM,
    HEV_PANEL_OPEN,
    HEV_LEVER,
    HEV_SOCKET,             /* a socket has drunk a beam */
    HEV_BRIDGE,
    HEV_SHATTER,            /* an ice sculpture broke */
    HEV_COIN,
    HEV_SWEEP,              /* a low chandelier swings through */
    HEV_BEAM_ON,
    HEV_ICICLE,
    HEV_SPIKES,
    HEV_WARP,
    HEV_LOFT,               /* all fairies free: the hidden room's mirror appears */
    HEV_FINALE,             /* the doors are reached */
    HEV_MIRROR_BREAK,
    HEV_COUNT
} HallsEventKind;

typedef struct HallsEvent {
    HallsEventKind what;
    Vec2 at;
} HallsEvent;

typedef struct Halls {
    bool present;
    CourtierField courtiers;            /* the creatures... */
    PrismSpriteField prisms;
    GlassSentinelField sentinels;
    HallsPropField props;               /* ...and the palace's furniture, mirrors and machines */

    HallsLayout layout;
    int mirrors_col, gallery_col, atrium_col;     /* where the Hall of Mirrors, the Chandelier Gallery and the Crystal Atrium begin */

    HallsLink links[MAX_HALLS_LINKS];
    int link_count;
    HallsSweep sweeps[MAX_HALLS_SWEEPS];
    int sweep_count;
    HallsBeam beams[MAX_HALLS_BEAMS];
    int beam_count;
    HallsSocket sockets[MAX_HALLS_SOCKETS];
    int socket_count;
    PortcullisField bars;               /* the sliding panels' bars (the fort's gates, two columns wide) */
    HallsPanel panels[MAX_HALLS_PANELS];
    int panel_count;
    Vec2 loft_in, loft_out;             /* the hidden room's mirror: where it appears, and where it leads */
    bool loft_open;

    float clock;
    bool finale;                        /* the stage is won */
    float finale_time;
    int broken;                         /* mirrors shattered so far */

    HallsEvent events[MAX_HALLS_EVENTS];
    int event_count;                    /* of the last tick */
} Halls;

/* Notes a thing that happened this tick (a full list drops the newest). */
void halls_event(Halls *halls, HallsEventKind what, Vec2 at);

#endif /* BERNIE_HALLS_H */
