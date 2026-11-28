#ifndef GWIN_3D_RENDERING_H
#define GWIN_3D_RENDERING_H

typedef struct{
  float x;
  float y;
  float z;
}gwin_3D_vector;

typedef struct{
  float ambient_coefficient;
  float diffuse_coefficient;
  float specular_coefficient;
  float shininess;
  unsigned char R;
  unsigned char G;
  unsigned char B;
}gwin_3D_material;

// the material pointer should point to one of the materials of the materials array that is given to the scene together with
// the triangles array, many triangles can point to the same material, the triangle does not own the material, the scene owns
// both arrays and deallocates both when it is deleted
typedef struct{
  gwin_3D_vector points[3];
  gwin_3D_material *material;
}gwin_3D_triangle;

#endif
