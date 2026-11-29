#ifndef GWIN_3D_RENDERING_COORDINATOR_H
#define GWIN_3D_RENDERING_COORDINATOR_H

#include "gwin_3D_virtual_scenes.h"

// ray traces the virtual scene (one ray through the center of each pixel of the scene screen, the nearest triangle hit is
// colored with the Phong model, with shadows) into a virtual screen and puts that virtual screen in the 2D realtime queue,
// the pixels where no triangle is hit stay black,
// returns 0 on success and then the virtual scene is deleted (and its three arrays deallocated), so the caller must not use it anymore,
// on error -1 (NULL parameter), -2 (virtual screen request failed), -3 (queue refused the virtual screen),
// -5 (the virtual scene cannot be rendered, the reason is logged) or -6 (error while tracing) the virtual scene is not touched
// and still belongs to the caller,
// on error -4 the virtual screen is already in the queue but the virtual scene could not be deleted
signed char gwin_3D_render_virtual_scene(gwin_3D_virtual_scene *which_virtual_scene);

#endif
