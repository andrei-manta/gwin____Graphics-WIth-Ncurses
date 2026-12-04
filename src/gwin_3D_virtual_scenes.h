#ifndef GWIN_3D_VIRTUAL_SCENES_H
#define GWIN_3D_VIRTUAL_SCENES_H

#include <pthread.h>
#include "gwin_3D_rendering.h"

// the triangles array, the materials array and the lights array are allocated on the heap by the user and then given to the
// scene, from that point on the scene owns all three and deallocates them when the scene is deleted
typedef struct{
  gwin_3D_triangle *triangles;
  signed int triangle_count;
  gwin_3D_material *materials;
  signed int material_count;
  gwin_3D_scene_light *lights;
  signed int light_count;
  unsigned char ambient_R;                  // ambient light of the whole scene, 255 is full intensity
  unsigned char ambient_G;
  unsigned char ambient_B;
  gwin_3D_vector camera_position;           // position of the camera in the world
  gwin_3D_vector camera_up_vector;          // the direction that is up for the camera and the screen, must not be parallel to the
                                            // line from the camera to the center of the screen
  gwin_3D_vector screen_center_position;    // position in the world of the center point of the screen the rays pass through
  signed short screen_pixel_rows;           // taken from the logical rows of the terminal when the scene is requested
  signed short screen_pixel_columns;        // taken from the logical columns of the terminal when the scene is requested
  float screen_physical_height;             // size of the screen in the world
  float screen_physical_width;
}gwin_3D_virtual_scene;

typedef struct gwin_3D_virtual_scenes_table_node gwin_3D_virtual_scenes_table_node;

struct gwin_3D_virtual_scenes_table_node{
  gwin_3D_virtual_scene current_scene;
  gwin_3D_virtual_scenes_table_node *next_scene;
};

typedef struct{
  gwin_3D_virtual_scenes_table_node *first;
  gwin_3D_virtual_scenes_table_node *last;
  pthread_mutex_t mutex;
}gwin_3D_virtual_scenes_table;

extern gwin_3D_virtual_scenes_table _gwin_3D_virtual_scenes_table;

signed char gwin_init_3D_virtual_scenes(void);
signed char gwin_request_3D_virtual_scene(gwin_3D_virtual_scene **where_to_store_virtual_scene_address);
signed char gwin_delete_3D_virtual_scene(gwin_3D_virtual_scene *scene);

// on success the caller must not use or free the triangles, materials and lights pointers anymore, on error the caller
// still owns all three
signed char gwin_give_triangles_to_3D_virtual_scene(gwin_3D_virtual_scene *which_virtual_scene, gwin_3D_triangle *triangles,
                                                    signed int triangle_count, gwin_3D_material *materials,
                                                    signed int material_count, gwin_3D_scene_light *lights,
                                                    signed int light_count);

#endif
