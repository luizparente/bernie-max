/*
 * slide_view.h - Where Glacier Slide's world lies on the screen: the camera moves down the mountain as well as along it, so a world point (x, y) is at
 * screen (x + ox, y + oy). Every draw_slide_* call takes one (the shake of a fast run is already in it).
 */
#ifndef BERNIE_SLIDE_VIEW_H
#define BERNIE_SLIDE_VIEW_H

typedef struct SlideView {
    int ox;             /* screen x of world x = 0 */
    int oy;             /* screen y of world y = 0 */
    int w;              /* the screen's width, px */
} SlideView;

#endif /* BERNIE_SLIDE_VIEW_H */
