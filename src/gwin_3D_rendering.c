#include <math.h>
#include <stddef.h>
#include "gwin_constants.h"
#include "gwin_colors.h"
#include "gwin_3D_rendering.h"
#include "gwin_logging.h"
#include "gwin_error_handling.h"
#define _XOPEN_SOURCE_EXTENDED
#include <ncursesw/ncurses.h>

gwin_3D_vector gwin_3D_vector_add(gwin_3D_vector first, gwin_3D_vector second)
{
  gwin_3D_vector result;

  result.x = first.x + second.x;
  result.y = first.y + second.y;
  result.z = first.z + second.z;

  return result;
}

gwin_3D_vector gwin_3D_vector_subtract(gwin_3D_vector first, gwin_3D_vector second)
{
  gwin_3D_vector result;

  result.x = first.x - second.x;
  result.y = first.y - second.y;
  result.z = first.z - second.z;

  return result;
}

gwin_3D_vector gwin_3D_vector_scale(gwin_3D_vector vector, float factor)
{
  gwin_3D_vector result;

  result.x = vector.x * factor;
  result.y = vector.y * factor;
  result.z = vector.z * factor;

  return result;
}

float gwin_3D_vector_dot(gwin_3D_vector first, gwin_3D_vector second)
{
  return first.x * second.x + first.y * second.y + first.z * second.z;
}

gwin_3D_vector gwin_3D_vector_cross(gwin_3D_vector first, gwin_3D_vector second)
{
  gwin_3D_vector result;

  result.x = first.y * second.z - first.z * second.y;
  result.y = first.z * second.x - first.x * second.z;
  result.z = first.x * second.y - first.y * second.x;

  return result;
}

float gwin_3D_vector_length(gwin_3D_vector vector)
{
  return sqrtf(gwin_3D_vector_dot(vector, vector));
}

gwin_3D_vector gwin_3D_vector_normalize(gwin_3D_vector vector)
{
  float length = gwin_3D_vector_length(vector);

  if(length < 0.000001f)
  {
    gwin_3D_vector zero_vector;

    zero_vector.x = 0.0f;
    zero_vector.y = 0.0f;
    zero_vector.z = 0.0f;

    return zero_vector;
  }

  return gwin_3D_vector_scale(vector, 1.0f / length);
}

gwin_3D_vector gwin_3D_triangle_normal(gwin_3D_triangle *triangle)
{
  if(triangle == (gwin_3D_triangle *)NULL)
  {
    gwin_3D_vector zero_vector;

    zero_vector.x = 0.0f;
    zero_vector.y = 0.0f;
    zero_vector.z = 0.0f;

    return zero_vector;
  }

  gwin_3D_vector first_edge = gwin_3D_vector_subtract(triangle->points[1], triangle->points[0]);
  gwin_3D_vector second_edge = gwin_3D_vector_subtract(triangle->points[2], triangle->points[0]);

  return gwin_3D_vector_normalize(gwin_3D_vector_cross(first_edge, second_edge));
}

// Moller-Trumbore
signed char gwin_3D_ray_triangle_intersection(gwin_3D_vector ray_origin, gwin_3D_vector ray_direction,
                                              gwin_3D_triangle *triangle, float *where_to_store_distance)
{
  if(triangle == (gwin_3D_triangle *)NULL)
  {
    gwin_log_function_error("this function itself", "received NULL pointer as parameter", -1,
                            "gwin_3D_ray_triangle_intersection()");

    return (signed char)-1;
  }

  if(where_to_store_distance == (float *)NULL)
  {
    gwin_log_function_error("this function itself", "received NULL pointer as parameter", -1,
                            "gwin_3D_ray_triangle_intersection()");

    return (signed char)-1;
  }

  gwin_3D_vector first_edge = gwin_3D_vector_subtract(triangle->points[1], triangle->points[0]);
  gwin_3D_vector second_edge = gwin_3D_vector_subtract(triangle->points[2], triangle->points[0]);
  gwin_3D_vector direction_cross_second_edge = gwin_3D_vector_cross(ray_direction, second_edge);
  float determinant = gwin_3D_vector_dot(first_edge, direction_cross_second_edge);

  // the ray is parallel to the triangle, or the triangle has no area
  if(fabsf(determinant) < 0.00000001f)
  {
    return (signed char)1;
  }

  float inverse_determinant = 1.0f / determinant;
  gwin_3D_vector first_point_to_origin = gwin_3D_vector_subtract(ray_origin, triangle->points[0]);

  float first_coordinate = gwin_3D_vector_dot(first_point_to_origin, direction_cross_second_edge) * inverse_determinant;

  if(first_coordinate < 0.0f || first_coordinate > 1.0f)
  {
    return (signed char)1;
  }

  gwin_3D_vector origin_cross_first_edge = gwin_3D_vector_cross(first_point_to_origin, first_edge);
  float second_coordinate = gwin_3D_vector_dot(ray_direction, origin_cross_first_edge) * inverse_determinant;

  if(second_coordinate < 0.0f || first_coordinate + second_coordinate > 1.0f)
  {
    return (signed char)1;
  }

  float distance = gwin_3D_vector_dot(second_edge, origin_cross_first_edge) * inverse_determinant;

  // hits too close to the origin are ignored, otherwise a ray starting on a surface would hit that same surface
  if(distance <= 0.0001f)
  {
    return (signed char)1;
  }

  *where_to_store_distance = distance;

  return (signed char)0;
}

signed char gwin_3D_phong_color(gwin_3D_vector hit_point, gwin_3D_vector normal, gwin_3D_vector direction_to_viewer,
                                gwin_3D_material *material, unsigned char ambient_R, unsigned char ambient_G,
                                unsigned char ambient_B, gwin_3D_scene_light *lights, signed int light_count,
                                gwin_3D_triangle *triangles, signed int triangle_count,
                                unsigned char *where_to_store_R, unsigned char *where_to_store_G,
                                unsigned char *where_to_store_B)
{
  if(material == (gwin_3D_material *)NULL || where_to_store_R == (unsigned char *)NULL ||
     where_to_store_G == (unsigned char *)NULL || where_to_store_B == (unsigned char *)NULL)
  {
    gwin_log_function_error("this function itself", "received NULL pointer as parameter", -1, "gwin_3D_phong_color()");

    return (signed char)-1;
  }

  normal = gwin_3D_vector_normalize(normal);
  direction_to_viewer = gwin_3D_vector_normalize(direction_to_viewer);

  float material_red = (float)material->R / 255.0f;
  float material_green = (float)material->G / 255.0f;
  float material_blue = (float)material->B / 255.0f;

  // ambient: the material color tints it
  float red = material->ambient_coefficient * ((float)ambient_R / 255.0f) * material_red;
  float green = material->ambient_coefficient * ((float)ambient_G / 255.0f) * material_green;
  float blue = material->ambient_coefficient * ((float)ambient_B / 255.0f) * material_blue;

  for(signed int light = 0; light < light_count; light++)
  {
    gwin_3D_vector point_to_light = gwin_3D_vector_subtract(lights[light].position, hit_point);
    float light_distance = gwin_3D_vector_length(point_to_light);

    // the light is on the point itself
    if(light_distance < 0.000001f)
    {
      continue;
    }

    gwin_3D_vector direction_to_light = gwin_3D_vector_scale(point_to_light, 1.0f / light_distance);
    float normal_dot_light = gwin_3D_vector_dot(normal, direction_to_light);

    // the light is behind the surface or exactly edge on
    if(normal_dot_light <= 0.0f)
    {
      continue;
    }

    // shadow ray: starts a little above the surface, towards the light, anything hit before the light is in the way
    gwin_3D_vector shadow_origin = gwin_3D_vector_add(hit_point, gwin_3D_vector_scale(normal, 0.001f));
    gwin_3D_vector shadow_origin_to_light = gwin_3D_vector_subtract(lights[light].position, shadow_origin);
    float shadow_distance = gwin_3D_vector_length(shadow_origin_to_light);
    gwin_3D_vector shadow_direction = gwin_3D_vector_normalize(shadow_origin_to_light);
    int in_shadow = 0;

    for(signed int triangle = 0; triangle < triangle_count && in_shadow == 0 && shadow_distance >= 0.000001f; triangle++)
    {
      float blocker_distance = 0.0f;

      signed char gwin_3D_ray_triangle_intersection_return =
        gwin_3D_ray_triangle_intersection(shadow_origin, shadow_direction, &triangles[triangle], &blocker_distance);

      if(gwin_3D_ray_triangle_intersection_return < (signed char)0)
      {
        gwin_log_function_error("gwin_3D_ray_triangle_intersection()", "returned with error",
                                gwin_3D_ray_triangle_intersection_return, "gwin_3D_phong_color()");

        return (signed char)-2;
      }

      if(gwin_3D_ray_triangle_intersection_return == (signed char)0 && blocker_distance < shadow_distance)
      {
        in_shadow = 1;
      }
    }

    if(in_shadow != 0)
    {
      continue;
    }

    // diffuse: the material color tints it
    float diffuse_amount = material->diffuse_coefficient * normal_dot_light;

    red += diffuse_amount * ((float)lights[light].diffuse_R / 255.0f) * material_red;
    green += diffuse_amount * ((float)lights[light].diffuse_G / 255.0f) * material_green;
    blue += diffuse_amount * ((float)lights[light].diffuse_B / 255.0f) * material_blue;

    // specular: the light mirrored around the normal against the direction to the viewer, only the light color is used
    gwin_3D_vector mirrored_light = gwin_3D_vector_subtract(gwin_3D_vector_scale(normal, 2.0f * normal_dot_light), direction_to_light);
    float mirrored_light_dot_viewer = gwin_3D_vector_dot(mirrored_light, direction_to_viewer);

    if(mirrored_light_dot_viewer > 0.0f)
    {
      float specular_amount = material->specular_coefficient * powf(mirrored_light_dot_viewer, material->shininess);

      red += specular_amount * ((float)lights[light].specular_R / 255.0f);
      green += specular_amount * ((float)lights[light].specular_G / 255.0f);
      blue += specular_amount * ((float)lights[light].specular_B / 255.0f);
    }
  }

  if(red > 1.0f)
  {
    red = 1.0f;
  }
  if(green > 1.0f)
  {
    green = 1.0f;
  }
  if(blue > 1.0f)
  {
    blue = 1.0f;
  }
  if(red < 0.0f)
  {
    red = 0.0f;
  }
  if(green < 0.0f)
  {
    green = 0.0f;
  }
  if(blue < 0.0f)
  {
    blue = 0.0f;
  }

  *where_to_store_R = (unsigned char)(red * 255.0f + 0.5f);
  *where_to_store_G = (unsigned char)(green * 255.0f + 0.5f);
  *where_to_store_B = (unsigned char)(blue * 255.0f + 0.5f);

  return (signed char)0;
}
