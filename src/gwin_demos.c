#include <math.h>
#include <stdlib.h>
#include "gwin_demos.h"
#include "gwin_3D_rendering.h"
#include "gwin_3D_virtual_scenes.h"
#include "gwin_3D_rendering_coordinator.h"
#include "gwin_2D_realtime_coordinator.h"
#include "gwin_logging.h"
#include "gwin_error_handling.h"

signed char gwin_demo_3D_orbit(signed short frames_per_second)
{
  if(frames_per_second <= (signed short)0)
  {
    gwin_log_function_error("this function itself", "frames_per_second is not positive", -1, "gwin_demo_3D_orbit()");

    return (signed char)-1;
  }

  int orbit_seconds = 60;
  int orbit_laps = 2;
  int orbit_frames = (int)frames_per_second * orbit_seconds;

  for(int orbit_frame = 0; orbit_frame < orbit_frames; orbit_frame++)
  {
    gwin_3D_virtual_scene *demo_scene = (gwin_3D_virtual_scene *)NULL;

    signed char gwin_request_3D_virtual_scene_return = gwin_request_3D_virtual_scene(&demo_scene);

    if(gwin_request_3D_virtual_scene_return != (signed char)0)
    {
      gwin_log_function_error("gwin_request_3D_virtual_scene()", "returned with error", gwin_request_3D_virtual_scene_return,
                              "gwin_demo_3D_orbit()");

      return (signed char)-2;
    }

    gwin_3D_triangle *demo_triangles = (gwin_3D_triangle *)malloc((size_t)30 * sizeof(gwin_3D_triangle));
    gwin_3D_material *demo_materials = (gwin_3D_material *)malloc((size_t)4 * sizeof(gwin_3D_material));
    gwin_3D_scene_light *demo_lights = (gwin_3D_scene_light *)malloc((size_t)1 * sizeof(gwin_3D_scene_light));

    if(demo_triangles == (gwin_3D_triangle *)NULL || demo_materials == (gwin_3D_material *)NULL ||
       demo_lights == (gwin_3D_scene_light *)NULL)
    {
      gwin_log_function_error("malloc()", "returned NULL", -1, "gwin_demo_3D_orbit()");
      free(demo_triangles);
      free(demo_materials);
      free(demo_lights);

      return (signed char)-3;
    }

    gwin_3D_vector demo_points[30] = {{-6.0f, 0.0f, -3.0f}, {6.0f, 0.0f, -3.0f}, {6.0f, 0.0f, 9.0f}, {-6.0f, 0.0f, 9.0f},
                                     {-1.5f, 0.0f, 1.5f}, {1.5f, 0.0f, 1.5f}, {1.5f, 0.0f, 4.5f}, {-1.5f, 0.0f, 4.5f},
                                     {0.0f, 2.5f, 3.0f},
                                     {-4.5f, 0.0f, 5.5f}, {-3.0f, 0.0f, 5.5f}, {-3.0f, 0.0f, 7.0f}, {-4.5f, 0.0f, 7.0f},
                                     {-4.5f, 1.5f, 5.5f}, {-3.0f, 1.5f, 5.5f}, {-3.0f, 1.5f, 7.0f}, {-4.5f, 1.5f, 7.0f},
                                     {3.5f, 0.0f, 5.5f}, {5.0f, 0.0f, 5.5f}, {5.0f, 0.0f, 7.0f}, {3.5f, 0.0f, 7.0f},
                                     {4.25f, 1.8f, 6.25f},
                                     {-4.5f, 0.0f, -1.5f}, {-3.8f, 0.0f, -1.5f}, {-3.8f, 0.0f, -0.8f}, {-4.5f, 0.0f, -0.8f},
                                     {-4.5f, 3.5f, -1.5f}, {-3.8f, 3.5f, -1.5f}, {-3.8f, 3.5f, -0.8f}, {-4.5f, 3.5f, -0.8f}};

    int demo_triangle_points[30][3] = {{0, 3, 2}, {0, 2, 1},
                                       {4, 5, 8}, {5, 6, 8}, {6, 7, 8}, {7, 4, 8},
                                       {9, 10, 14}, {9, 14, 13}, {10, 11, 15}, {10, 15, 14}, {11, 12, 16}, {11, 16, 15},
                                       {12, 9, 13}, {12, 13, 16}, {13, 14, 15}, {13, 15, 16},
                                       {17, 18, 21}, {18, 19, 21}, {19, 20, 21}, {20, 17, 21},
                                       {22, 23, 27}, {22, 27, 26}, {23, 24, 28}, {23, 28, 27}, {24, 25, 29}, {24, 29, 28},
                                       {25, 22, 26}, {25, 26, 29}, {26, 27, 28}, {26, 28, 29}};

    int demo_triangle_materials[30] = {0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2};

    for(int triangle = 0; triangle < 30; triangle++)
    {
      for(int point = 0; point < 3; point++)
      {
        demo_triangles[triangle].points[point] = demo_points[demo_triangle_points[triangle][point]];
      }

      demo_triangles[triangle].material = &demo_materials[demo_triangle_materials[triangle]];
    }

    demo_materials[0] = (gwin_3D_material){0.25f, 0.8f, 0.2f, 20.0f, 90, 160, 90};
    demo_materials[1] = (gwin_3D_material){0.25f, 0.8f, 0.6f, 40.0f, 220, 70, 50};
    demo_materials[2] = (gwin_3D_material){0.25f, 0.8f, 0.5f, 30.0f, 70, 110, 220};
    demo_materials[3] = (gwin_3D_material){0.25f, 0.8f, 0.7f, 60.0f, 230, 200, 60};

    demo_lights[0] = (gwin_3D_scene_light){{4.0f, 6.0f, -2.0f}, 255, 255, 255, 255, 255, 255};

    signed char gwin_give_triangles_to_3D_virtual_scene_return =
      gwin_give_triangles_to_3D_virtual_scene(demo_scene, demo_triangles, (signed int)30, demo_materials, (signed int)4,
                                              demo_lights, (signed int)1);

    if(gwin_give_triangles_to_3D_virtual_scene_return != (signed char)0)
    {
      gwin_log_function_error("gwin_give_triangles_to_3D_virtual_scene()", "returned with error",
                              gwin_give_triangles_to_3D_virtual_scene_return, "gwin_demo_3D_orbit()");
      free(demo_triangles);
      free(demo_materials);
      free(demo_lights);

      return (signed char)-4;
    }

    float orbit_progress = (float)orbit_frame / (float)orbit_frames;
    float orbit_angle = 2.0f * 3.14159265f * (float)orbit_laps * orbit_progress;
    float orbit_height = 4.0f - 2.0f * sinf(2.0f * 3.14159265f * orbit_progress);
    gwin_3D_vector demo_camera_position = {10.0f * sinf(orbit_angle), orbit_height, 3.0f - 10.0f * cosf(orbit_angle)};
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

    signed char gwin_3D_render_virtual_scene_return = gwin_3D_render_virtual_scene(demo_scene);

    if(gwin_3D_render_virtual_scene_return != (signed char)0)
    {
      gwin_log_function_error("gwin_3D_render_virtual_scene()", "returned with error", gwin_3D_render_virtual_scene_return,
                              "gwin_demo_3D_orbit()");

      return (signed char)-5;
    }
  }

  signed char gwin_2D_realtime_run_return = gwin_2D_realtime_run(frames_per_second);

  if(gwin_2D_realtime_run_return != (signed char)0)
  {
    gwin_log_function_error("gwin_2D_realtime_run()", "returned with error", gwin_2D_realtime_run_return, "gwin_demo_3D_orbit()");

    return (signed char)-6;
  }

  return (signed char)0;
}
