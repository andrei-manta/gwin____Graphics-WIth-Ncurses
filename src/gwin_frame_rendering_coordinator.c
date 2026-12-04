#include <stdlib.h>
#include <math.h>
#include <pthread.h>
#include <unistd.h>
#include "gwin_frame_rendering_coordinator.h"
#include "gwin_3D_rendering.h"
#include "gwin_3D_virtual_scenes.h"
#include "gwin_3D_rendering_coordinator.h"
#include "gwin_virtual_screens.h"
#include "gwin_2D_realtime_coordinator.h"
#include "gwin_logging.h"
#include "gwin_error_handling.h"

typedef struct{
  signed int first_frame;
  signed int frame_step;
  signed int total_frames;
  signed int orbit_laps;
  gwin_virtual_screen **frame_virtual_screens;
  signed char *frame_was_queued;
  signed char result;
}gwin_frame_rendering_thread_arguments;

static void *gwin_frame_rendering_thread_function(void *thread_arguments_pointer)
{
  gwin_frame_rendering_thread_arguments *thread_arguments =
    (gwin_frame_rendering_thread_arguments *)thread_arguments_pointer;

  thread_arguments->result = (signed char)0;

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

  for(signed int frame = thread_arguments->first_frame; frame < thread_arguments->total_frames;
      frame += thread_arguments->frame_step)
  {
    gwin_3D_virtual_scene *frame_scene = (gwin_3D_virtual_scene *)NULL;

    signed char gwin_request_3D_virtual_scene_return = gwin_request_3D_virtual_scene(&frame_scene);

    if(gwin_request_3D_virtual_scene_return != (signed char)0)
    {
      gwin_log_function_error("gwin_request_3D_virtual_scene()", "returned with error", gwin_request_3D_virtual_scene_return,
                              "gwin_frame_rendering_thread_function()");
      thread_arguments->result = (signed char)-1;

      return (void *)NULL;
    }

    gwin_3D_triangle *frame_triangles = (gwin_3D_triangle *)malloc((size_t)30 * sizeof(gwin_3D_triangle));
    gwin_3D_material *frame_materials = (gwin_3D_material *)malloc((size_t)4 * sizeof(gwin_3D_material));
    gwin_3D_scene_light *frame_lights = (gwin_3D_scene_light *)malloc((size_t)1 * sizeof(gwin_3D_scene_light));

    if(frame_triangles == (gwin_3D_triangle *)NULL || frame_materials == (gwin_3D_material *)NULL ||
       frame_lights == (gwin_3D_scene_light *)NULL)
    {
      gwin_log_function_error("malloc()", "returned NULL", -1, "gwin_frame_rendering_thread_function()");
      free(frame_triangles);
      free(frame_materials);
      free(frame_lights);

      signed char gwin_delete_3D_virtual_scene_return = gwin_delete_3D_virtual_scene(frame_scene);

      if(gwin_delete_3D_virtual_scene_return != (signed char)0)
      {
        gwin_log_function_error("gwin_delete_3D_virtual_scene()", "returned with error", gwin_delete_3D_virtual_scene_return,
                                "gwin_frame_rendering_thread_function()");
      }

      thread_arguments->result = (signed char)-2;

      return (void *)NULL;
    }

    for(int triangle = 0; triangle < 30; triangle++)
    {
      for(int point = 0; point < 3; point++)
      {
        frame_triangles[triangle].points[point] = demo_points[demo_triangle_points[triangle][point]];
      }

      frame_triangles[triangle].material = &frame_materials[demo_triangle_materials[triangle]];
    }

    frame_materials[0] = (gwin_3D_material){0.25f, 0.8f, 0.2f, 20.0f, 90, 160, 90};
    frame_materials[1] = (gwin_3D_material){0.25f, 0.8f, 0.6f, 40.0f, 220, 70, 50};
    frame_materials[2] = (gwin_3D_material){0.25f, 0.8f, 0.5f, 30.0f, 70, 110, 220};
    frame_materials[3] = (gwin_3D_material){0.25f, 0.8f, 0.7f, 60.0f, 230, 200, 60};

    frame_lights[0] = (gwin_3D_scene_light){{4.0f, 6.0f, -2.0f}, 255, 255, 255, 255, 255, 255};

    signed char gwin_give_triangles_to_3D_virtual_scene_return =
      gwin_give_triangles_to_3D_virtual_scene(frame_scene, frame_triangles, (signed int)30, frame_materials, (signed int)4,
                                              frame_lights, (signed int)1);

    if(gwin_give_triangles_to_3D_virtual_scene_return != (signed char)0)
    {
      gwin_log_function_error("gwin_give_triangles_to_3D_virtual_scene()", "returned with error",
                              gwin_give_triangles_to_3D_virtual_scene_return, "gwin_frame_rendering_thread_function()");
      free(frame_triangles);
      free(frame_materials);
      free(frame_lights);

      signed char gwin_delete_3D_virtual_scene_return = gwin_delete_3D_virtual_scene(frame_scene);

      if(gwin_delete_3D_virtual_scene_return != (signed char)0)
      {
        gwin_log_function_error("gwin_delete_3D_virtual_scene()", "returned with error", gwin_delete_3D_virtual_scene_return,
                                "gwin_frame_rendering_thread_function()");
      }

      thread_arguments->result = (signed char)-3;

      return (void *)NULL;
    }

    float orbit_progress = (float)frame / (float)thread_arguments->total_frames;
    float orbit_angle = 2.0f * 3.14159265f * (float)thread_arguments->orbit_laps * orbit_progress;
    float orbit_height = 4.0f - 2.0f * sinf(2.0f * 3.14159265f * orbit_progress);
    gwin_3D_vector frame_camera_position = {10.0f * sinf(orbit_angle), orbit_height, 3.0f - 10.0f * cosf(orbit_angle)};
    gwin_3D_vector frame_camera_target = {0.0f, 0.8f, 3.0f};
    gwin_3D_vector frame_camera_forward = gwin_3D_vector_normalize(gwin_3D_vector_subtract(frame_camera_target,
                                                                                           frame_camera_position));

    frame_scene->camera_position = frame_camera_position;
    frame_scene->camera_up_vector.x = 0.0f;
    frame_scene->camera_up_vector.y = 1.0f;
    frame_scene->camera_up_vector.z = 0.0f;
    frame_scene->screen_center_position = gwin_3D_vector_add(frame_camera_position, frame_camera_forward);
    frame_scene->screen_physical_height = 1.0f;
    frame_scene->screen_physical_width = frame_scene->screen_physical_height * (float)frame_scene->screen_pixel_columns /
                                         (float)frame_scene->screen_pixel_rows;
    frame_scene->ambient_R = (unsigned char)60;
    frame_scene->ambient_G = (unsigned char)60;
    frame_scene->ambient_B = (unsigned char)70;

    signed char gwin_3D_render_virtual_scene_return =
      gwin_3D_render_virtual_scene(frame_scene, thread_arguments->frame_virtual_screens[frame]);

    if(gwin_3D_render_virtual_scene_return == (signed char)0 || gwin_3D_render_virtual_scene_return == (signed char)-4)
    {
      thread_arguments->frame_was_queued[frame] = (signed char)1;
    }

    if(gwin_3D_render_virtual_scene_return != (signed char)0)
    {
      gwin_log_function_error("gwin_3D_render_virtual_scene()", "returned with error", gwin_3D_render_virtual_scene_return,
                              "gwin_frame_rendering_thread_function()");

      if(gwin_3D_render_virtual_scene_return != (signed char)-4)
      {
        signed char gwin_delete_3D_virtual_scene_return = gwin_delete_3D_virtual_scene(frame_scene);

        if(gwin_delete_3D_virtual_scene_return != (signed char)0)
        {
          gwin_log_function_error("gwin_delete_3D_virtual_scene()", "returned with error",
                                  gwin_delete_3D_virtual_scene_return, "gwin_frame_rendering_thread_function()");
        }
      }

      thread_arguments->result = (signed char)-4;

      return (void *)NULL;
    }
  }

  return (void *)NULL;
}

signed char gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit(void)
{
  signed short frames_per_second = (signed short)30;
  signed int orbit_seconds = (signed int)60;
  signed int orbit_laps = (signed int)2;
  signed int total_frames = (signed int)frames_per_second * orbit_seconds;

  long processor_count = sysconf(_SC_NPROCESSORS_ONLN);
  signed int thread_count = (signed int)1;

  if(processor_count > (long)1)
  {
    thread_count = (signed int)processor_count;
  }

  if(thread_count > total_frames)
  {
    thread_count = total_frames;
  }

  gwin_virtual_screen **frame_virtual_screens =
    (gwin_virtual_screen **)malloc((size_t)total_frames * sizeof(gwin_virtual_screen *));
  signed char *frame_was_queued = (signed char *)calloc((size_t)total_frames, sizeof(signed char));
  pthread_t *threads = (pthread_t *)malloc((size_t)thread_count * sizeof(pthread_t));
  gwin_frame_rendering_thread_arguments *all_thread_arguments =
    (gwin_frame_rendering_thread_arguments *)malloc((size_t)thread_count * sizeof(gwin_frame_rendering_thread_arguments));

  if(frame_virtual_screens == (gwin_virtual_screen **)NULL || frame_was_queued == (signed char *)NULL ||
     threads == (pthread_t *)NULL || all_thread_arguments == (gwin_frame_rendering_thread_arguments *)NULL)
  {
    gwin_log_function_error("malloc()/calloc()", "returned NULL", -1,
                            "gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit()");
    free(frame_virtual_screens);
    free(frame_was_queued);
    free(threads);
    free(all_thread_arguments);

    return (signed char)-1;
  }

  signed char coordinator_result = (signed char)0;
  signed int requested_screen_count = (signed int)0;

  for(signed int frame = (signed int)0; frame < total_frames && coordinator_result == (signed char)0; frame++)
  {
    signed char gwin_request_virtual_screen_return = gwin_request_virtual_screen(&frame_virtual_screens[frame]);

    if(gwin_request_virtual_screen_return != (signed char)0)
    {
      gwin_log_function_error("gwin_request_virtual_screen()", "returned with error", gwin_request_virtual_screen_return,
                              "gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit()");
      coordinator_result = (signed char)-2;
    }
    else
    {
      requested_screen_count++;
    }
  }

  signed int created_thread_count = (signed int)0;

  for(signed int thread = (signed int)0; thread < thread_count && coordinator_result == (signed char)0; thread++)
  {
    all_thread_arguments[thread].first_frame = thread;
    all_thread_arguments[thread].frame_step = thread_count;
    all_thread_arguments[thread].total_frames = total_frames;
    all_thread_arguments[thread].orbit_laps = orbit_laps;
    all_thread_arguments[thread].frame_virtual_screens = frame_virtual_screens;
    all_thread_arguments[thread].frame_was_queued = frame_was_queued;
    all_thread_arguments[thread].result = (signed char)0;

    int pthread_create_return = pthread_create(&threads[thread], (const pthread_attr_t *)NULL,
                                               gwin_frame_rendering_thread_function, &all_thread_arguments[thread]);

    if(pthread_create_return != 0)
    {
      gwin_log_function_error("pthread_create()", "returned with error", (signed int)pthread_create_return,
                              "gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit()");
      coordinator_result = (signed char)-3;
    }
    else
    {
      created_thread_count++;
    }
  }

  for(signed int thread = (signed int)0; thread < created_thread_count; thread++)
  {
    int pthread_join_return = pthread_join(threads[thread], (void **)NULL);

    if(pthread_join_return != 0)
    {
      gwin_log_function_error("pthread_join()", "returned with error", (signed int)pthread_join_return,
                              "gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit()");

      if(coordinator_result == (signed char)0)
      {
        coordinator_result = (signed char)-4;
      }
    }
    else if(all_thread_arguments[thread].result != (signed char)0)
    {
      gwin_log_function_error("gwin_frame_rendering_thread_function()", "thread ended with error",
                              (signed int)all_thread_arguments[thread].result,
                              "gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit()");

      if(coordinator_result == (signed char)0)
      {
        coordinator_result = (signed char)-5;
      }
    }
  }

  for(signed int frame = (signed int)0; frame < requested_screen_count; frame++)
  {
    if(frame_was_queued[frame] == (signed char)0)
    {
      signed char gwin_delete_virtual_screen_return = gwin_delete_virtual_screen(frame_virtual_screens[frame]);

      if(gwin_delete_virtual_screen_return != (signed char)0)
      {
        gwin_log_function_error("gwin_delete_virtual_screen()", "returned with error", gwin_delete_virtual_screen_return,
                                "gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit()");
      }
    }
  }

  free(frame_virtual_screens);
  free(frame_was_queued);
  free(threads);
  free(all_thread_arguments);

  if(coordinator_result != (signed char)0)
  {
    return coordinator_result;
  }

  signed char gwin_2D_realtime_run_return = gwin_2D_realtime_run(frames_per_second);

  if(gwin_2D_realtime_run_return != (signed char)0)
  {
    gwin_log_function_error("gwin_2D_realtime_run()", "returned with error", gwin_2D_realtime_run_return,
                            "gwin_frame_rendering_coordinator_run_hardcoded_3D_orbit()");

    return (signed char)-6;
  }

  return (signed char)0;
}
