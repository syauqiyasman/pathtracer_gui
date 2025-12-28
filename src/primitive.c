#include "primitive.h"
#include <math.h>

// Ray-sphere intersection
bool sphere_hit(const Sphere* sphere, const Ray* ray, float t_min, float t_max,
                HitRecord* rec) {
    // Implementasi ray-sphere intersection menggunakan persamaan kuadrat
    // Hint:
    // 1. Hitung vector dari ray origin ke sphere center: oc = ray->origin - sphere->center
    // 2. Setup persamaan kuadrat at² + bt + c = 0
    //    a = dot(ray->direction, ray->direction)
    //    half_b = dot(oc, ray->direction)
    //    c = dot(oc, oc) - radius²
    // 3. Hitung discriminant = half_b² - ac
    // 4. Jika discriminant < 0, tidak ada intersection (return false)
    // 5. Hitung kedua root: t = (-half_b ± √discriminant) / a
    // 6. Pilih root terdekat yang berada dalam range [t_min, t_max]
    // 7. Isi HitRecord:
    //    - rec->t = root yang valid
    //    - rec->point = ray_at(*ray, rec->t)
    //    - rec->normal = normalized(point - center)
    //    - rec->front_face = dot(ray->direction, normal) < 0

    Vec3 oc = vec3_sub(ray->origin, sphere->center);
    float a = vec3_length_squared(ray->direction);
    float half_b = vec3_dot(oc, ray->direction);
    float c = vec3_length_squared(oc) - sphere->radius * sphere->radius;

    float discriminant = half_b * half_b - a * c;
    if (discriminant < 0) return false;

    float sqrtd = sqrtf(discriminant);

    float root = (-half_b - sqrtd) / a;
    if (root < t_min || root > t_max) {
        root = (-half_b + sqrtd) / a;
        if (root < t_min || root > t_max)
            return false;
    }

    rec->t = root;
    rec->point = ray_at(*ray, rec->t);

    Vec3 outward_normal = vec3_scale(vec3_sub(rec->point, sphere->center), 1.0f / sphere->radius);

    rec->front_face = vec3_dot(ray->direction, outward_normal) < 0;
    rec->normal = rec->front_face ? outward_normal : vec3_scale(outward_normal, -1.0f);

    return true;
}

// Ray-triangle intersection (Möller-Trumbore algorithm)
bool triangle_hit(const Triangle* triangle, const Ray* ray, float t_min, float t_max,
                  HitRecord* rec) {
    // Implementasi Möller-Trumbore algorithm untuk ray-triangle intersection
    // Hint:
    // 1. Hitung edge vectors: edge1 = v1 - v0, edge2 = v2 - v0
    // 2. Hitung h = cross(ray->direction, edge2)
    // 3. Hitung a = dot(edge1, h)
    // 4. Jika |a| < EPSILON, ray parallel dengan triangle (return false)
    // 5. Hitung f = 1/a
    // 6. Hitung s = ray->origin - v0
    // 7. Hitung u = f * dot(s, h)
    // 8. Cek jika u < 0 atau u > 1 (di luar triangle)
    // 9. Hitung q = cross(s, edge1)
    // 10. Hitung v = f * dot(ray->direction, q)
    // 11. Cek jika v < 0 atau u + v > 1 (di luar triangle)
    // 12. Hitung t = f * dot(edge2, q)
    // 13. Cek jika t dalam range [t_min, t_max]
    // 14. Isi HitRecord dengan t, point, dan normal

    const float EPSILON = 0.0000001f;

    // Implementasi algoritma di sini

    Vec3 edge1 = vec3_sub(triangle->v1, triangle->v0);
    Vec3 edge2 = vec3_sub(triangle->v2, triangle->v0);

    Vec3 h = vec3_cross(ray->direction, edge2);
    float a = vec3_dot(edge1, h);

    if (a > -EPSILON && a < EPSILON) return false;

    float f = 1.0f / a;
    Vec3 s = vec3_sub(ray->origin, triangle->v0);
    float u = f * vec3_dot(s, h);

    if (u < 0.0f || u > 1.0f) return false;

    Vec3 q = vec3_cross(s, edge1);
    float v = f * vec3_dot(ray->direction, q);

    if (v < 0.0f || u + v > 1.0f) return false;

    float t = f * vec3_dot(edge2, q);

    if (t < t_min || t > t_max) return false;

    rec->t = t;
    rec->point = ray_at(*ray, t);

    Vec3 normal = vec3_normalize(vec3_cross(edge1, edge2));

    rec->front_face = vec3_dot(ray->direction, normal) < 0;
    rec->normal = rec->front_face ? normal : vec3_scale(normal, -1.0f);

    return true;
}

// Generic primitive hit test
bool primitive_hit(const Primitive* prim, const Ray* ray, float t_min, float t_max,
                   HitRecord* rec) {
    bool hit = false;

    switch (prim->type) {
        case PRIMITIVE_SPHERE:
            hit = sphere_hit(&prim->sphere, ray, t_min, t_max, rec);
            break;
        case PRIMITIVE_TRIANGLE:
            hit = triangle_hit(&prim->triangle, ray, t_min, t_max, rec);
            break;
        default:
            return false;
    }

    if (hit) {
        rec->material = &prim->material;
    }

    return hit;
}