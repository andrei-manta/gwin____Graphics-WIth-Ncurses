#ifndef GWIN_3D_VIRTUAL_SCENES_H
#define GWIN_3D_VIRTUAL_SCENES_H

#include "gwin_3D_rendering.h"

typedef struct{
  gwin_3D_vector points[3];
}gwin_3D_triangle;

// the triangles array is allocated on the heap by the user and then given to the scene, from that point on the scene
// owns it and deallocates it when the scene is deleted
typedef struct{
  gwin_3D_triangle *triangles;
  signed int triangle_count;
}gwin_3D_virtual_scene;

typedef struct gwin_3D_virtual_scenes_table_node gwin_3D_virtual_scenes_table_node;

struct gwin_3D_virtual_scenes_table_node{
  gwin_3D_virtual_scene current_scene;
  gwin_3D_virtual_scenes_table_node *next_scene;
};

typedef struct{
  gwin_3D_virtual_scenes_table_node *first;
  gwin_3D_virtual_scenes_table_node *last;
}gwin_3D_virtual_scenes_table;

extern gwin_3D_virtual_scenes_table _gwin_3D_virtual_scenes_table;

signed char gwin_init_3D_virtual_scenes(void);
signed char gwin_request_3D_virtual_scene(gwin_3D_virtual_scene **where_to_store_virtual_scene_address);
signed char gwin_delete_3D_virtual_scene(gwin_3D_virtual_scene *scene);

// on success the caller must not use or free the triangles pointer anymore, on error the caller still owns it
signed char gwin_give_triangles_to_3D_virtual_scene(gwin_3D_virtual_scene *which_virtual_scene, gwin_3D_triangle *triangles,
                                                    signed int triangle_count);

#endif
