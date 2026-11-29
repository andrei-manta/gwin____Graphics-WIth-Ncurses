#include <stddef.h>
#include "gwin_3D_rendering_coordinator.h"
#include "gwin_3D_rendering.h"
#include "gwin_virtual_screens.h"
#include "gwin_2D_realtime_coordinator.h"
#include "gwin_logging.h"
#include "gwin_error_handling.h"

// traces one ray from the camera along ray_direction, if it hits a triangle the pixel (row, column) of the output virtual
// screen gets the Phong color of the nearest hit, if it hits nothing the pixel is not touched
static signed char gwin_3D_trace_ray_into_pixel(gwin_3D_virtual_scene *scene, gwin_virtual_screen *output_virtual_screen,
                                                signed short row, signed short column, gwin_3D_vector ray_direction)
{
  float nearest_distance = 0.0f;
  signed int nearest_triangle = (signed int)-1;

  for(signed int triangle = 0; triangle < scene->triangle_count; triangle++)
  {
    float distance = 0.0f;

    signed char gwin_3D_ray_triangle_intersection_return =
      gwin_3D_ray_triangle_intersection(scene->camera_position, ray_direction, &scene->triangles[triangle], &distance);

    if(gwin_3D_ray_triangle_intersection_return < (signed char)0)
    {
      gwin_log_function_error("gwin_3D_ray_triangle_intersection()", "returned with error",
                              gwin_3D_ray_triangle_intersection_return, "gwin_3D_trace_ray_into_pixel()");

      return (signed char)-1;
    }

    if(gwin_3D_ray_triangle_intersection_return == (signed char)0 &&
       (nearest_triangle < (signed int)0 || distance < nearest_distance))
    {
      nearest_distance = distance;
      nearest_triangle = triangle;
    }
  }

  if(nearest_triangle < (signed int)0)
  {
    return (signed char)0;
  }

  gwin_3D_vector hit_point = gwin_3D_vector_add(scene->camera_position, gwin_3D_vector_scale(ray_direction, nearest_distance));
  gwin_3D_vector normal = gwin_3D_triangle_normal(&scene->triangles[nearest_triangle]);

  // triangles are two sided, so the normal is turned to the side the ray comes from
  if(gwin_3D_vector_dot(normal, ray_direction) > 0.0f)
  {
    normal = gwin_3D_vector_scale(normal, -1.0f);
  }

  unsigned char R = (unsigned char)0;
  unsigned char G = (unsigned char)0;
  unsigned char B = (unsigned char)0;

  signed char gwin_3D_phong_color_return =
    gwin_3D_phong_color(hit_point, normal, gwin_3D_vector_scale(ray_direction, -1.0f), scene->triangles[nearest_triangle].material,
                        scene->ambient_R, scene->ambient_G, scene->ambient_B, scene->lights, scene->light_count,
                        scene->triangles, scene->triangle_count, &R, &G, &B);

  if(gwin_3D_phong_color_return != (signed char)0)
  {
    gwin_log_function_error("gwin_3D_phong_color()", "returned with error", gwin_3D_phong_color_return,
                            "gwin_3D_trace_ray_into_pixel()");

    return (signed char)-2;
  }

  signed char gwin_write_pixel_to_virtual_screen_return =
    gwin_write_pixel_to_virtual_screen(output_virtual_screen, row, column, R, G, B);

  if(gwin_write_pixel_to_virtual_screen_return != (signed char)0)
  {
    gwin_log_function_error("gwin_write_pixel_to_virtual_screen()", "returned with error",
                            gwin_write_pixel_to_virtual_screen_return, "gwin_3D_trace_ray_into_pixel()");

    return (signed char)-3;
  }

  return (signed char)0;
}

signed char gwin_3D_render_virtual_scene(gwin_3D_virtual_scene *which_virtual_scene)
{
  if(which_virtual_scene == (gwin_3D_virtual_scene *)NULL)
  {
    gwin_log_function_error("this function itself", "received NULL pointer as parameter", -1, "gwin_3D_render_virtual_scene()");

    return (signed char)-1;
  }

  // everything about the scene is checked before anything is allocated

  if(which_virtual_scene->triangles == (gwin_3D_triangle *)NULL || which_virtual_scene->materials == (gwin_3D_material *)NULL ||
     which_virtual_scene->lights == (gwin_3D_scene_light *)NULL || which_virtual_scene->triangle_count <= (signed int)0 ||
     which_virtual_scene->material_count <= (signed int)0 || which_virtual_scene->light_count <= (signed int)0)
  {
    gwin_log_function_error("this function itself", "virtual scene has no triangles, materials or lights", -5,
                            "gwin_3D_render_virtual_scene()");

    return (signed char)-5;
  }

  if(which_virtual_scene->screen_pixel_rows <= (signed short)0 || which_virtual_scene->screen_pixel_columns <= (signed short)0 ||
     which_virtual_scene->screen_physical_height <= 0.0f || which_virtual_scene->screen_physical_width <= 0.0f)
  {
    gwin_log_function_error("this function itself", "screen of the virtual scene has no size", -5,
                            "gwin_3D_render_virtual_scene()");

    return (signed char)-5;
  }

  if(which_virtual_scene->screen_pixel_rows != _gwin_virtual_screens_table.virtual_screen_rows ||
     which_virtual_scene->screen_pixel_columns != _gwin_virtual_screens_table.virtual_screen_columns)
  {
    gwin_log_function_error("this function itself", "pixel size of the scene screen is not the size of the virtual screens", -5,
                            "gwin_3D_render_virtual_scene()");

    return (signed char)-5;
  }

  // forward goes from the camera to the center of the screen, right and true up are the other two axes of the screen
  gwin_3D_vector forward = gwin_3D_vector_normalize(gwin_3D_vector_subtract(which_virtual_scene->screen_center_position,
                                                                           which_virtual_scene->camera_position));

  if(gwin_3D_vector_length(forward) == 0.0f)
  {
    gwin_log_function_error("this function itself", "camera is on the center of the screen", -5,
                            "gwin_3D_render_virtual_scene()");

    return (signed char)-5;
  }

  gwin_3D_vector right = gwin_3D_vector_cross(forward, gwin_3D_vector_normalize(which_virtual_scene->camera_up_vector));

  if(gwin_3D_vector_length(right) < 0.000001f)
  {
    gwin_log_function_error("this function itself", "up vector is zero or parallel to the view direction", -5,
                            "gwin_3D_render_virtual_scene()");

    return (signed char)-5;
  }

  right = gwin_3D_vector_normalize(right);
  gwin_3D_vector true_up = gwin_3D_vector_cross(right, forward);

  for(signed int triangle = 0; triangle < which_virtual_scene->triangle_count; triangle++)
  {
    if(which_virtual_scene->triangles[triangle].material == (gwin_3D_material *)NULL)
    {
      gwin_log_function_error("this function itself", "a triangle has no material", -5, "gwin_3D_render_virtual_scene()");

      return (signed char)-5;
    }
  }

  // a newly requested virtual screen is all black, which is what the pixels where no triangle is hit stay
  gwin_virtual_screen *output_virtual_screen = (gwin_virtual_screen *)NULL;

  signed char gwin_request_virtual_screen_return = gwin_request_virtual_screen(&output_virtual_screen);

  if(gwin_request_virtual_screen_return != (signed char)0)
  {
    gwin_log_function_error("gwin_request_virtual_screen()", "returned with error", gwin_request_virtual_screen_return,
                            "gwin_3D_render_virtual_scene()");

    return (signed char)-2;
  }

  signed short rows = which_virtual_scene->screen_pixel_rows;
  signed short columns = which_virtual_scene->screen_pixel_columns;

  for(signed short row = (signed short)0; row < rows; row++)
  {
    for(signed short column = (signed short)0; column < columns; column++)
    {
      // center of this pixel on the screen, row 0 is the top and column 0 is the left
      float right_offset = (((float)column + 0.5f) / (float)columns - 0.5f) * which_virtual_scene->screen_physical_width;
      float up_offset = (0.5f - ((float)row + 0.5f) / (float)rows) * which_virtual_scene->screen_physical_height;

      gwin_3D_vector pixel_center = gwin_3D_vector_add(which_virtual_scene->screen_center_position,
                                                       gwin_3D_vector_add(gwin_3D_vector_scale(right, right_offset),
                                                                          gwin_3D_vector_scale(true_up, up_offset)));

      gwin_3D_vector ray_direction = gwin_3D_vector_normalize(gwin_3D_vector_subtract(pixel_center,
                                                                                      which_virtual_scene->camera_position));

      signed char gwin_3D_trace_ray_into_pixel_return =
        gwin_3D_trace_ray_into_pixel(which_virtual_scene, output_virtual_screen, row, column, ray_direction);

      if(gwin_3D_trace_ray_into_pixel_return != (signed char)0)
      {
        gwin_log_function_error("gwin_3D_trace_ray_into_pixel()", "returned with error", gwin_3D_trace_ray_into_pixel_return,
                                "gwin_3D_render_virtual_scene()");

        // the virtual screen was never queued, so it is still ours to deallocate
        signed char gwin_delete_virtual_screen_return = gwin_delete_virtual_screen(output_virtual_screen);

        if(gwin_delete_virtual_screen_return != (signed char)0)
        {
          gwin_log_function_error("gwin_delete_virtual_screen()", "returned with error", gwin_delete_virtual_screen_return,
                                  "gwin_3D_render_virtual_scene()");
        }

        return (signed char)-6;
      }
    }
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
