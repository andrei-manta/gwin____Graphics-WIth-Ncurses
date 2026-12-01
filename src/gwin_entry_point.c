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
#include "gwin_demos.h"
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

  signed char gwin_demo_3D_orbit_return = gwin_demo_3D_orbit((signed short)30);

  if(gwin_demo_3D_orbit_return != (signed char)0)
  {
    gwin_log_function_error("gwin_demo_3D_orbit()", "returned with error", gwin_demo_3D_orbit_return, "main()");
    gwin_end_terminal_graphics();

    return (signed int)-1;
  }

  gwin_end_terminal_graphics();

  return (signed int)0;
}
