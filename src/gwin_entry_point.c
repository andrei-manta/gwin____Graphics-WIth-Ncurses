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
#include "gwin_PPM_file_handling.h"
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

  // the test is made for 48 x 80 logical pixels, which is a 24 x 80 terminal
  if(_gwin_terminal_capabilities.logical_rows < (signed short)48 || _gwin_terminal_capabilities.logical_columns < (signed short)80)
  {
    gwin_log_function_error("this function itself", "terminal is too small, need at least 24 lines and 80 columns", -1, "main()");
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  // small test of the 3D virtual scenes: request a scene, give it 2 triangles and 1 material, read them back through the scene,
  // delete the scene (which also deallocates the triangles and the materials), nothing is drawn, only logged
  gwin_3D_virtual_scene *test_virtual_scene = (gwin_3D_virtual_scene *)NULL;

  signed char gwin_request_3D_virtual_scene_return = gwin_request_3D_virtual_scene(&test_virtual_scene);

  if(gwin_request_3D_virtual_scene_return != (signed char)0)
  {
    gwin_log_function_error("gwin_request_3D_virtual_scene()", "returned with error", gwin_request_3D_virtual_scene_return, "main()");
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  gwin_3D_triangle *test_triangles = (gwin_3D_triangle *)malloc((size_t)2 * sizeof(gwin_3D_triangle));

  if(test_triangles == (gwin_3D_triangle *)NULL)
  {
    gwin_log_function_error("malloc()", "returned NULL", -1, "main()");
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  gwin_3D_material *test_materials = (gwin_3D_material *)malloc((size_t)1 * sizeof(gwin_3D_material));

  if(test_materials == (gwin_3D_material *)NULL)
  {
    gwin_log_function_error("malloc()", "returned NULL", -1, "main()");
    free(test_triangles);
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  test_materials[0].ambient_coefficient = 0.1f;
  test_materials[0].diffuse_coefficient = 0.7f;
  test_materials[0].specular_coefficient = 0.5f;
  test_materials[0].shininess = 32.0f;
  test_materials[0].R = (unsigned char)200;
  test_materials[0].G = (unsigned char)100;
  test_materials[0].B = (unsigned char)50;

  // triangle t, point p is at (t, p, 1), both triangles use the one material
  for(int triangle = 0; triangle < 2; triangle++)
  {
    for(int point = 0; point < 3; point++)
    {
      test_triangles[triangle].points[point].x = (float)triangle;
      test_triangles[triangle].points[point].y = (float)point;
      test_triangles[triangle].points[point].z = 1.0f;
    }

    test_triangles[triangle].material = &test_materials[0];
  }

  signed char gwin_give_triangles_to_3D_virtual_scene_return =
    gwin_give_triangles_to_3D_virtual_scene(test_virtual_scene, test_triangles, (signed int)2, test_materials, (signed int)1);

  if(gwin_give_triangles_to_3D_virtual_scene_return != (signed char)0)
  {
    gwin_log_function_error("gwin_give_triangles_to_3D_virtual_scene()", "returned with error",
                            gwin_give_triangles_to_3D_virtual_scene_return, "main()");
    free(test_triangles);
    free(test_materials);
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  // the scene owns the triangles and the materials now, so test_triangles and test_materials are not used anymore,
  // everything is read through the scene
  int failed_3D_checks = 0;

  failed_3D_checks += (test_virtual_scene->triangle_count != (signed int)2);
  failed_3D_checks += (test_virtual_scene->triangles[0].points[0].x != 0.0f);
  failed_3D_checks += (test_virtual_scene->triangles[0].points[1].y != 1.0f);
  failed_3D_checks += (test_virtual_scene->triangles[1].points[2].x != 1.0f);
  failed_3D_checks += (test_virtual_scene->triangles[1].points[2].y != 2.0f);
  failed_3D_checks += (test_virtual_scene->triangles[1].points[2].z != 1.0f);
  failed_3D_checks += (test_virtual_scene->material_count != (signed int)1);
  failed_3D_checks += (test_virtual_scene->triangles[1].material != &test_virtual_scene->materials[0]);
  failed_3D_checks += (test_virtual_scene->triangles[1].material->shininess != 32.0f);
  failed_3D_checks += (test_virtual_scene->materials[0].B != (unsigned char)50);

  signed char gwin_delete_3D_virtual_scene_return = gwin_delete_3D_virtual_scene(test_virtual_scene);

  if(gwin_delete_3D_virtual_scene_return != (signed char)0)
  {
    gwin_log_function_error("gwin_delete_3D_virtual_scene()", "returned with error", gwin_delete_3D_virtual_scene_return, "main()");
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  // nothing else uses the scenes table, so it must be empty again
  failed_3D_checks += (_gwin_3D_virtual_scenes_table.first != (gwin_3D_virtual_scenes_table_node *)NULL);
  failed_3D_checks += (_gwin_3D_virtual_scenes_table.last != (gwin_3D_virtual_scenes_table_node *)NULL);

  if(failed_3D_checks != 0)
  {
    gwin_log_function_error("3D virtual scene test", "some checks failed", failed_3D_checks, "main()");
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  snprintf(debug_buf, 64, "3D virtual scene test passed");
  gwin_log(debug_buf);

  int last_y = (int)_gwin_terminal_capabilities.logical_rows - (int)1;
  int last_x = (int)_gwin_terminal_capabilities.logical_columns - (int)1;

  signed short frames_per_second = (signed short)30;
  int total_frames = 120;

  // all the frames are drawn and queued first, then the realtime loop shows one per tick and deallocates it
  for(int frame_number = 0; frame_number < total_frames; frame_number++)
  {
    gwin_virtual_screen *frame_virtual_screen = (gwin_virtual_screen *)NULL;

    signed char gwin_request_virtual_screen_return = gwin_request_virtual_screen(&frame_virtual_screen);

    if(gwin_request_virtual_screen_return != (signed char)0)
    {
      gwin_log_function_error("gwin_request_virtual_screen()", "returned with error", gwin_request_virtual_screen_return, "main()");
      gwin_end_terminal_graphics();

      return (signed int)-1;
    }

    // goes from 2 to last_x - 2 over the frames
    int sweep_x = 2 + frame_number * (last_x - 4) / (total_frames - 1);

    // goes from 8 to last_x - 8 over the frames
    int circle_x = 8 + frame_number * (last_x - 16) / (total_frames - 1);

    // goes from 0 to 255 over the frames, the colours are made from it
    int fade = frame_number * 255 / (total_frames - 1);

    int failed_draw_calls = 0;

    // line, fixed at the top left, its other end sweeps along the bottom (starts vertical, then turns into diagonals),
    // goes from red to yellow
    failed_draw_calls += (gwin_draw_line_made_of_one_color(frame_virtual_screen, (signed short)2, (signed short)2,
                                                           (signed short)(last_y - 2), (signed short)sweep_x,
                                                           255, (unsigned char)fade, 0) != (signed char)0);

    // point, moves along the middle row from right to left, goes from white to magenta
    failed_draw_calls += (gwin_draw_point(frame_virtual_screen, (signed short)(last_y / 2), (signed short)(last_x - sweep_x),
                                          255, (unsigned char)(255 - fade), 255) != (signed char)0);

    // circle, moves along the lower part from left to right, goes from cyan to magenta
    failed_draw_calls += (gwin_draw_circle_made_of_one_color(frame_virtual_screen, (signed short)(last_y - 10),
                                                             (signed short)circle_x, (signed short)6,
                                                             (unsigned char)fade, (unsigned char)(255 - fade), 255) != (signed char)0);

    if(failed_draw_calls != 0)
    {
      gwin_log_function_error("gwin_draw_*()", "some draw calls returned error", failed_draw_calls, "main()");
      gwin_end_terminal_graphics();

      return (signed int)-1;
    }

    signed char gwin_2D_realtime_enqueue_virtual_screen_return = gwin_2D_realtime_enqueue_virtual_screen(frame_virtual_screen);

    if(gwin_2D_realtime_enqueue_virtual_screen_return != (signed char)0)
    {
      gwin_log_function_error("gwin_2D_realtime_enqueue_virtual_screen()", "returned with error",
                              gwin_2D_realtime_enqueue_virtual_screen_return, "main()");
      gwin_end_terminal_graphics();

      return (signed int)-1;
    }
  }

  // after the last frame the screen just stays on it, the loop only ends on error (or Ctrl+C)
  signed char gwin_2D_realtime_run_return = gwin_2D_realtime_run(frames_per_second);

  if(gwin_2D_realtime_run_return != (signed char)0)
  {
    gwin_log_function_error("gwin_2D_realtime_run()", "returned with error", gwin_2D_realtime_run_return, "main()");
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  gwin_end_terminal_graphics();

  return (signed int)0;
}
