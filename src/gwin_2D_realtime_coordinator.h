#ifndef GWIN_2D_REALTIME_COORDINATOR_H
#define GWIN_2D_REALTIME_COORDINATOR_H

#include "gwin_virtual_screens.h"

typedef struct gwin_2D_realtime_queue_node gwin_2D_realtime_queue_node;

struct gwin_2D_realtime_queue_node{
  gwin_virtual_screen *virtual_screen;
  gwin_2D_realtime_queue_node *next_node;
};

typedef struct{
  gwin_2D_realtime_queue_node *first;
  gwin_2D_realtime_queue_node *last;
}gwin_2D_realtime_queue;

extern gwin_2D_realtime_queue _gwin_2D_realtime_queue;

signed char gwin_init_2D_realtime_queue(void);

signed char gwin_2D_realtime_enqueue_virtual_screen(gwin_virtual_screen *which_virtual_screen);

// shows the virtual screens of the queue one after the other, one per tick with frames_per_second ticks per second, and
// deallocates each one after it is shown, returns 0 when the queue is empty (also when it was empty to begin with),
// returns -1 if frames_per_second is not positive (nothing is shown), -2 if a virtual screen could not be shown and -3 if
// it could not be deallocated, on error the virtual screens that were not shown yet are still in the queue
signed char gwin_2D_realtime_run(signed short frames_per_second);

#endif
