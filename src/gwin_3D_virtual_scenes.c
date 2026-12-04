#include <stdlib.h>
#include <pthread.h>
#include "gwin_3D_virtual_scenes.h"
#include "gwin_terminal_capabilities.h"
#include "gwin_logging.h"
#include "gwin_error_handling.h"

gwin_3D_virtual_scenes_table _gwin_3D_virtual_scenes_table = {(gwin_3D_virtual_scenes_table_node *)NULL,
                                                              (gwin_3D_virtual_scenes_table_node *)NULL,
                                                              PTHREAD_MUTEX_INITIALIZER};

signed char gwin_init_3D_virtual_scenes(void)
{
  _gwin_3D_virtual_scenes_table.first = (gwin_3D_virtual_scenes_table_node *)NULL;
  _gwin_3D_virtual_scenes_table.last = (gwin_3D_virtual_scenes_table_node *)NULL;

  return (signed char)0;
}

signed char gwin_request_3D_virtual_scene(gwin_3D_virtual_scene **where_to_store_virtual_scene_address)
{
  if(where_to_store_virtual_scene_address == NULL)
  {
    gwin_log_function_error("this function itself", "received NULL pointer as parameter", -1, "gwin_request_3D_virtual_scene()");

    return (signed char)-1;
  }

  gwin_3D_virtual_scenes_table_node *new_virtual_scene = (gwin_3D_virtual_scenes_table_node *)malloc(sizeof(gwin_3D_virtual_scenes_table_node));

  if(new_virtual_scene == (gwin_3D_virtual_scenes_table_node *)NULL)
  {
    gwin_log_function_error("malloc()", "returned NULL", -1, "gwin_request_3D_virtual_scene()");
    return (signed char)-2;
  }

  new_virtual_scene->current_scene.triangles = (gwin_3D_triangle *)NULL;
  new_virtual_scene->current_scene.triangle_count = (signed int)0;
  new_virtual_scene->current_scene.materials = (gwin_3D_material *)NULL;
  new_virtual_scene->current_scene.material_count = (signed int)0;
  new_virtual_scene->current_scene.lights = (gwin_3D_scene_light *)NULL;
  new_virtual_scene->current_scene.light_count = (signed int)0;
  new_virtual_scene->current_scene.ambient_R = (unsigned char)0;
  new_virtual_scene->current_scene.ambient_G = (unsigned char)0;
  new_virtual_scene->current_scene.ambient_B = (unsigned char)0;

  // everything about the camera starts at zero, except for the pixel size of the screen
  new_virtual_scene->current_scene.camera_position.x = 0.0f;
  new_virtual_scene->current_scene.camera_position.y = 0.0f;
  new_virtual_scene->current_scene.camera_position.z = 0.0f;
  new_virtual_scene->current_scene.camera_up_vector.x = 0.0f;
  new_virtual_scene->current_scene.camera_up_vector.y = 0.0f;
  new_virtual_scene->current_scene.camera_up_vector.z = 0.0f;
  new_virtual_scene->current_scene.screen_center_position.x = 0.0f;
  new_virtual_scene->current_scene.screen_center_position.y = 0.0f;
  new_virtual_scene->current_scene.screen_center_position.z = 0.0f;
  new_virtual_scene->current_scene.screen_pixel_rows = _gwin_terminal_capabilities.logical_rows;
  new_virtual_scene->current_scene.screen_pixel_columns = _gwin_terminal_capabilities.logical_columns;
  new_virtual_scene->current_scene.screen_physical_height = 0.0f;
  new_virtual_scene->current_scene.screen_physical_width = 0.0f;

  new_virtual_scene->next_scene = (gwin_3D_virtual_scenes_table_node *)NULL;

  pthread_mutex_lock(&_gwin_3D_virtual_scenes_table.mutex);

  if(_gwin_3D_virtual_scenes_table.first == (gwin_3D_virtual_scenes_table_node *)NULL)
  {
    _gwin_3D_virtual_scenes_table.first = new_virtual_scene;
    _gwin_3D_virtual_scenes_table.last = new_virtual_scene;
  }
  else
  {
    _gwin_3D_virtual_scenes_table.last->next_scene = new_virtual_scene;
    _gwin_3D_virtual_scenes_table.last = new_virtual_scene;
  }

  *where_to_store_virtual_scene_address = &_gwin_3D_virtual_scenes_table.last->current_scene;

  pthread_mutex_unlock(&_gwin_3D_virtual_scenes_table.mutex);

  return (signed char)0;
}

signed char gwin_delete_3D_virtual_scene(gwin_3D_virtual_scene *scene)
{
  if(scene == NULL)
  {
    gwin_log_function_error("this function itself", "received NULL pointer as parameter", -1, "gwin_delete_3D_virtual_scene()");
    return (signed char)-1;
  }

  pthread_mutex_lock(&_gwin_3D_virtual_scenes_table.mutex);

  gwin_3D_virtual_scenes_table_node *prev = NULL;
  gwin_3D_virtual_scenes_table_node *node = _gwin_3D_virtual_scenes_table.first;

  while(node != NULL && &node->current_scene != scene)
  {
    prev = node;
    node = node->next_scene;
  }

  if(node == NULL)
  {
    pthread_mutex_unlock(&_gwin_3D_virtual_scenes_table.mutex);
    gwin_log_function_error("this function itself", "virtual scene not found in table", -1, "gwin_delete_3D_virtual_scene()");
    return (signed char)-2;
  }

  if(prev == NULL)
  {
    _gwin_3D_virtual_scenes_table.first = node->next_scene;
  }
  else
  {
    prev->next_scene = node->next_scene;
  }

  if(node == _gwin_3D_virtual_scenes_table.last)
  {
    _gwin_3D_virtual_scenes_table.last = prev;
  }

  pthread_mutex_unlock(&_gwin_3D_virtual_scenes_table.mutex);

  free(node->current_scene.triangles);
  free(node->current_scene.materials);
  free(node->current_scene.lights);
  free(node);

  return (signed char)0;
}

signed char gwin_give_triangles_to_3D_virtual_scene(gwin_3D_virtual_scene *which_virtual_scene, gwin_3D_triangle *triangles,
                                                    signed int triangle_count, gwin_3D_material *materials,
                                                    signed int material_count, gwin_3D_scene_light *lights,
                                                    signed int light_count)
{
  if(which_virtual_scene == (gwin_3D_virtual_scene *)NULL)
  {
    gwin_log_function_error("this function itself", "received NULL pointer as parameter", -1,
                            "gwin_give_triangles_to_3D_virtual_scene()");
    return (signed char)-1;
  }

  if(triangles == (gwin_3D_triangle *)NULL)
  {
    gwin_log_function_error("this function itself", "triangles is NULL", -2, "gwin_give_triangles_to_3D_virtual_scene()");
    return (signed char)-2;
  }

  if(triangle_count <= (signed int)0)
  {
    gwin_log_function_error("this function itself", "triangle_count is not positive", -3,
                            "gwin_give_triangles_to_3D_virtual_scene()");
    return (signed char)-3;
  }

  if(materials == (gwin_3D_material *)NULL)
  {
    gwin_log_function_error("this function itself", "materials is NULL", -5, "gwin_give_triangles_to_3D_virtual_scene()");
    return (signed char)-5;
  }

  if(material_count <= (signed int)0)
  {
    gwin_log_function_error("this function itself", "material_count is not positive", -6,
                            "gwin_give_triangles_to_3D_virtual_scene()");
    return (signed char)-6;
  }

  if(lights == (gwin_3D_scene_light *)NULL)
  {
    gwin_log_function_error("this function itself", "lights is NULL", -7, "gwin_give_triangles_to_3D_virtual_scene()");
    return (signed char)-7;
  }

  if(light_count <= (signed int)0)
  {
    gwin_log_function_error("this function itself", "light_count is not positive", -8,
                            "gwin_give_triangles_to_3D_virtual_scene()");
    return (signed char)-8;
  }

  if(which_virtual_scene->triangles != (gwin_3D_triangle *)NULL)
  {
    gwin_log_function_error("this function itself", "virtual scene already has triangles", -4,
                            "gwin_give_triangles_to_3D_virtual_scene()");
    return (signed char)-4;
  }

  which_virtual_scene->triangles = triangles;
  which_virtual_scene->triangle_count = triangle_count;
  which_virtual_scene->materials = materials;
  which_virtual_scene->material_count = material_count;
  which_virtual_scene->lights = lights;
  which_virtual_scene->light_count = light_count;

  return (signed char)0;
}
