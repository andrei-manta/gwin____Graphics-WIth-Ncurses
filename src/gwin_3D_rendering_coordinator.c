#include <stddef.h>
#include "gwin_3D_rendering_coordinator.h"
#include "gwin_virtual_screens.h"
#include "gwin_2D_realtime_coordinator.h"
#include "gwin_logging.h"
#include "gwin_error_handling.h"

signed char gwin_3D_render_virtual_scene(gwin_3D_virtual_scene *which_virtual_scene)
{
  if(which_virtual_scene == (gwin_3D_virtual_scene *)NULL)
  {
    gwin_log_function_error("this function itself", "received NULL pointer as parameter", -1, "gwin_3D_render_virtual_scene()");

    return (signed char)-1;
  }

  gwin_virtual_screen *output_virtual_screen = (gwin_virtual_screen *)NULL;

  signed char gwin_request_virtual_screen_return = gwin_request_virtual_screen(&output_virtual_screen);

  if(gwin_request_virtual_screen_return != (signed char)0)
  {
    gwin_log_function_error("gwin_request_virtual_screen()", "returned with error", gwin_request_virtual_screen_return,
                            "gwin_3D_render_virtual_scene()");

    return (signed char)-2;
  }

  signed char gwin_2D_realtime_enqueue_virtual_screen_return = gwin_2D_realtime_enqueue_virtual_screen(output_virtual_screen);

  if(gwin_2D_realtime_enqueue_virtual_screen_return != (signed char)0)
  {
    gwin_log_function_error("gwin_2D_realtime_enqueue_virtual_screen()", "returned with error",
                            gwin_2D_realtime_enqueue_virtual_screen_return, "gwin_3D_render_virtual_scene()");

    // the queue did not take the virtual screen, so it is still ours to deallocate
    signed char gwin_delete_virtual_screen_return = gwin_delete_virtual_screen(output_virtual_screen);

    if(gwin_delete_virtual_screen_return != (signed char)0)
    {
      gwin_log_function_error("gwin_delete_virtual_screen()", "returned with error", gwin_delete_virtual_screen_return,
                              "gwin_3D_render_virtual_scene()");
    }

    return (signed char)-3;
  }

  // the virtual screen is queued, so the virtual scene is not needed anymore
  signed char gwin_delete_3D_virtual_scene_return = gwin_delete_3D_virtual_scene(which_virtual_scene);

  if(gwin_delete_3D_virtual_scene_return != (signed char)0)
  {
    gwin_log_function_error("gwin_delete_3D_virtual_scene()", "returned with error", gwin_delete_3D_virtual_scene_return,
                            "gwin_3D_render_virtual_scene()");

    return (signed char)-4;
  }

  return (signed char)0;
}
