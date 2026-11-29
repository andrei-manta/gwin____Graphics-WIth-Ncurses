// remember to add each .c file in the kwargs of the compiler

#include <math.h>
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

  // small test of the 3D virtual scenes: request a scene, give it 2 triangles, 1 material and 1 light, read them back through the
  // scene, delete the scene (which also deallocates all three arrays), nothing is drawn, only logged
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

  gwin_3D_scene_light *test_lights = (gwin_3D_scene_light *)malloc((size_t)1 * sizeof(gwin_3D_scene_light));

  if(test_lights == (gwin_3D_scene_light *)NULL)
  {
    gwin_log_function_error("malloc()", "returned NULL", -1, "main()");
    free(test_triangles);
    free(test_materials);
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  test_lights[0].position.x = 0.0f;
  test_lights[0].position.y = 10.0f;
  test_lights[0].position.z = -5.0f;
  test_lights[0].diffuse_R = (unsigned char)200;
  test_lights[0].diffuse_G = (unsigned char)150;
  test_lights[0].diffuse_B = (unsigned char)100;
  test_lights[0].specular_R = (unsigned char)255;
  test_lights[0].specular_G = (unsigned char)255;
  test_lights[0].specular_B = (unsigned char)255;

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
    gwin_give_triangles_to_3D_virtual_scene(test_virtual_scene, test_triangles, (signed int)2, test_materials, (signed int)1,
                                            test_lights, (signed int)1);

  if(gwin_give_triangles_to_3D_virtual_scene_return != (signed char)0)
  {
    gwin_log_function_error("gwin_give_triangles_to_3D_virtual_scene()", "returned with error",
                            gwin_give_triangles_to_3D_virtual_scene_return, "main()");
    free(test_triangles);
    free(test_materials);
    free(test_lights);
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  // the scene owns the triangles, the materials and the lights now, so test_triangles, test_materials and test_lights are not
  // used anymore, everything is read through the scene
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
  failed_3D_checks += (test_virtual_scene->light_count != (signed int)1);
  failed_3D_checks += (test_virtual_scene->lights[0].position.z != -5.0f);
  failed_3D_checks += (test_virtual_scene->lights[0].diffuse_G != (unsigned char)150);
  failed_3D_checks += (test_virtual_scene->lights[0].specular_B != (unsigned char)255);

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

  // 5 seconds of 3D frames, each one is a new scene because rendering a scene deletes it, every frame is ray traced and queued
  // after the 2D frames, so the screen stays on the last one
  int orbit_seconds = 5;
  int orbit_frames = (int)frames_per_second * orbit_seconds;

  for(int orbit_frame = 0; orbit_frame < orbit_frames; orbit_frame++)
  {
    gwin_3D_virtual_scene *demo_scene = (gwin_3D_virtual_scene *)NULL;

    signed char gwin_request_3D_virtual_scene_demo_return = gwin_request_3D_virtual_scene(&demo_scene);

    if(gwin_request_3D_virtual_scene_demo_return != (signed char)0)
    {
      gwin_log_function_error("gwin_request_3D_virtual_scene()", "returned with error", gwin_request_3D_virtual_scene_demo_return, "main()");
      gwin_end_terminal_graphics();

      return (signed int)-1;
    }

    gwin_3D_triangle *demo_triangles = (gwin_3D_triangle *)malloc((size_t)6 * sizeof(gwin_3D_triangle));
    gwin_3D_material *demo_materials = (gwin_3D_material *)malloc((size_t)2 * sizeof(gwin_3D_material));
    gwin_3D_scene_light *demo_lights = (gwin_3D_scene_light *)malloc((size_t)1 * sizeof(gwin_3D_scene_light));

    if(demo_triangles == (gwin_3D_triangle *)NULL || demo_materials == (gwin_3D_material *)NULL ||
       demo_lights == (gwin_3D_scene_light *)NULL)
    {
      gwin_log_function_error("malloc()", "returned NULL", -1, "main()");
      free(demo_triangles);
      free(demo_materials);
      free(demo_lights);
      gwin_end_terminal_graphics();

      return (signed int)-1;
    }

    // points 0 to 3 are the corners of the floor, 4 to 7 are the corners of the base of the pyramid, 8 is its top
    gwin_3D_vector demo_points[9] = {{-6.0f, 0.0f, -3.0f}, {6.0f, 0.0f, -3.0f}, {6.0f, 0.0f, 9.0f}, {-6.0f, 0.0f, 9.0f},
                                     {-1.5f, 0.0f, 1.5f}, {1.5f, 0.0f, 1.5f}, {1.5f, 0.0f, 4.5f}, {-1.5f, 0.0f, 4.5f},
                                     {0.0f, 2.5f, 3.0f}};

    // the 2 triangles of the floor and then the 4 sides of the pyramid, as indexes in demo_points
    int demo_triangle_points[6][3] = {{0, 3, 2}, {0, 2, 1}, {4, 5, 8}, {5, 6, 8}, {6, 7, 8}, {7, 4, 8}};

    for(int triangle = 0; triangle < 6; triangle++)
    {
      for(int point = 0; point < 3; point++)
      {
        demo_triangles[triangle].points[point] = demo_points[demo_triangle_points[triangle][point]];
      }

      demo_triangles[triangle].material = &demo_materials[triangle < 2 ? 0 : 1];
    }

    // ambient, diffuse, specular, shininess, then R, G, B: a green floor and a red pyramid
    demo_materials[0] = (gwin_3D_material){0.25f, 0.8f, 0.2f, 20.0f, 90, 160, 90};
    demo_materials[1] = (gwin_3D_material){0.25f, 0.8f, 0.6f, 40.0f, 220, 70, 50};

    // position, then diffuse R, G, B and specular R, G, B: a white light in front of the pyramid, to the right and above it
    demo_lights[0] = (gwin_3D_scene_light){{4.0f, 6.0f, -2.0f}, 255, 255, 255, 255, 255, 255};

    signed char gwin_give_triangles_to_3D_virtual_scene_demo_return =
      gwin_give_triangles_to_3D_virtual_scene(demo_scene, demo_triangles, (signed int)6, demo_materials, (signed int)2,
                                              demo_lights, (signed int)1);

    if(gwin_give_triangles_to_3D_virtual_scene_demo_return != (signed char)0)
    {
      gwin_log_function_error("gwin_give_triangles_to_3D_virtual_scene()", "returned with error",
                              gwin_give_triangles_to_3D_virtual_scene_demo_return, "main()");
      free(demo_triangles);
      free(demo_materials);
      free(demo_lights);
      gwin_end_terminal_graphics();

      return (signed int)-1;
    }

    // the camera looks at the pyramid, the screen is 1 unit in front of the camera and as high as 1 unit,
    // its width follows the pixel size so that the pixels are square
    // the camera goes once around the pyramid, on a circle of radius 10 around its vertical axis, at a height of 3,
    // it starts in front of the pyramid, the light does not move so the lighting changes while the camera goes around
    float orbit_angle = 2.0f * 3.14159265f * (float)orbit_frame / (float)orbit_frames;
    gwin_3D_vector demo_camera_position = {10.0f * sinf(orbit_angle), 3.0f, 3.0f - 10.0f * cosf(orbit_angle)};
    gwin_3D_vector demo_camera_target = {0.0f, 0.8f, 3.0f};
    gwin_3D_vector demo_camera_forward = gwin_3D_vector_normalize(gwin_3D_vector_subtract(demo_camera_target, demo_camera_position));

    demo_scene->camera_position = demo_camera_position;
    demo_scene->camera_up_vector.x = 0.0f;
    demo_scene->camera_up_vector.y = 1.0f;
    demo_scene->camera_up_vector.z = 0.0f;
    demo_scene->screen_center_position = gwin_3D_vector_add(demo_camera_position, demo_camera_forward);
    demo_scene->screen_physical_height = 1.0f;
    demo_scene->screen_physical_width = demo_scene->screen_physical_height * (float)demo_scene->screen_pixel_columns /
                                        (float)demo_scene->screen_pixel_rows;
    demo_scene->ambient_R = (unsigned char)60;
    demo_scene->ambient_G = (unsigned char)60;
    demo_scene->ambient_B = (unsigned char)70;

    // this also deletes the scene
    signed char gwin_3D_render_virtual_scene_return = gwin_3D_render_virtual_scene(demo_scene);

    if(gwin_3D_render_virtual_scene_return != (signed char)0)
    {
      gwin_log_function_error("gwin_3D_render_virtual_scene()", "returned with error", gwin_3D_render_virtual_scene_return, "main()");
      gwin_end_terminal_graphics();

      return (signed int)-1;
    }
  }

  // after the last frame (the last 3D one) the screen just stays on it, the loop only ends on error (or Ctrl+C)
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
