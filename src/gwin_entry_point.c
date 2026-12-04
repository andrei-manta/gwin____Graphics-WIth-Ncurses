// remember to add each .c file in the kwargs of the compiler

#include <stdio.h>
#include <stdlib.h>
#include "gwin_terminal_capabilities.h"
#include "gwin_logging.h"
#include "gwin_error_handling.h"
#include "gwin_virtual_screens.h"
#include "gwin_2D_drawing.h"
#include "gwin_2D_realtime_coordinator.h"
#include "gwin_3D_virtual_scenes.h"
#include "gwin_3D_rendering_coordinator.h"
#include "gwin_PPM_file_handling.h"
#include "gwin_frame_rendering_coordinator.h"
#define _XOPEN_SOURCE_EXTENDED
#include <ncursesw/ncurses.h>

signed int main()
{

  signed char gwin_init_terminal_graphics_return = gwin_init_terminal_graphics();

  if(gwin_init_terminal_graphics_return != (signed char)0)
  {
    printf("Error number:%d in gwin initialisation. Aborting.\n", (signed int)gwin_init_terminal_graphics_return);

    return (signed int)-1;
  }

  char debug_buf[64];
  snprintf(debug_buf, 64, "Started gwin entry point...");
  gwin_log(debug_buf);

  if(_gwin_terminal_capabilities.logical_rows < (signed short)48 || _gwin_terminal_capabilities.logical_columns < (signed short)80)
  {
    gwin_log_function_error("this function itself", "terminal is too small, need at least 24 lines and 80 columns", -1, "main()");
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }
  signed char gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit_return =
    gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit();

  if(gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit_return != (signed char)0)
  {
    gwin_log_function_error("gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit()", "returned with error",
                            gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit_return, "main()");
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  gwin_end_terminal_graphics();

  return (signed int)0;
}
