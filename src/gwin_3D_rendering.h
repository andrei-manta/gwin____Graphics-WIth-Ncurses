#ifndef GWIN_3D_RENDERING_H
#define GWIN_3D_RENDERING_H

typedef struct{
  float x;
  float y;
  float z;
}gwin_3D_vector;

// the three coefficients are how much ambient, diffuse and specular light the material reflects, from 0.0 to 1.0
typedef struct{
  float ambient_coefficient;
  float diffuse_coefficient;
  float specular_coefficient;
  float shininess;                  // exponent of the specular term, the bigger it is the smaller and sharper the highlight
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

// the diffuse and the specular light of a light source are separate RGB intensities, 255 is full intensity
typedef struct{
  gwin_3D_vector position;
  unsigned char diffuse_R;
  unsigned char diffuse_G;
  unsigned char diffuse_B;
  unsigned char specular_R;
  unsigned char specular_G;
  unsigned char specular_B;
}gwin_3D_scene_light;

gwin_3D_vector gwin_3D_vector_add(gwin_3D_vector first, gwin_3D_vector second);
gwin_3D_vector gwin_3D_vector_subtract(gwin_3D_vector first, gwin_3D_vector second);
gwin_3D_vector gwin_3D_vector_scale(gwin_3D_vector vector, float factor);
float gwin_3D_vector_dot(gwin_3D_vector first, gwin_3D_vector second);
gwin_3D_vector gwin_3D_vector_cross(gwin_3D_vector first, gwin_3D_vector second);
float gwin_3D_vector_length(gwin_3D_vector vector);

// a vector that is too short to be normalized (length under 0.000001) gives the zero vector
gwin_3D_vector gwin_3D_vector_normalize(gwin_3D_vector vector);

// unit vector perpendicular to the triangle, which of the two sides it points to depends on the order of the points,
// a NULL triangle gives the zero vector
gwin_3D_vector gwin_3D_triangle_normal(gwin_3D_triangle *triangle);

// returns 0 and stores the distance along the ray if the ray hits the triangle in front of its origin (the ray direction
// should be a unit vector, so that the distance is in world units), 1 if it does not hit it, negative on error
signed char gwin_3D_ray_triangle_intersection(gwin_3D_vector ray_origin, gwin_3D_vector ray_direction,
                                              gwin_3D_triangle *triangle, float *where_to_store_distance);

// Phong color of a point on a surface, the normal and the direction to the viewer are normalized inside, the normal must point
// to the side of the viewer, a light only counts if nothing in the triangles array is between it and the point (shadows),
// ambient and light colors are 255 at full intensity
signed char gwin_3D_phong_color(gwin_3D_vector hit_point, gwin_3D_vector normal, gwin_3D_vector direction_to_viewer,
                                gwin_3D_material *material, unsigned char ambient_R, unsigned char ambient_G,
                                unsigned char ambient_B, gwin_3D_scene_light *lights, signed int light_count,
                                gwin_3D_triangle *triangles, signed int triangle_count,
                                unsigned char *where_to_store_R, unsigned char *where_to_store_G,
                                unsigned char *where_to_store_B);

#endif
