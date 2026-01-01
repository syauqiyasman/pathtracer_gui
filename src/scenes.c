#include "scenes.h"
#include "random.h"
#include <math.h>

#define MAX_OBJS 10
#define MAX_TRIES 100
#define ZONE_JITTER 20.0f

typedef enum {
    OBJ_SPHERE,
    OBJ_CUBE,
    OBJ_CYLINDER
} ObjType;

typedef struct {
    ObjType type;
    Vec3 pos;

    // Untuk sphere
    float radius;

    // Untuk cube (AABB half extent)
    Vec3 half_size;

    // Untuk cylinder
    float cyl_radius;
    float cyl_half_height;
} ObjBounds;

Vec3 rotate_x(Vec3 v, float a) {
    float c = cosf(a), s = sinf(a);
    return vec3_create(v.x, c*v.y - s*v.z, s*v.y + c*v.z);
}

Vec3 rotate_y(Vec3 v, float a) {
    float c = cosf(a), s = sinf(a);
    return vec3_create(c*v.x + s*v.z, v.y, -s*v.x + c*v.z);
}

Vec3 rotate_z(Vec3 v, float a) {
    float c = cosf(a), s = sinf(a);
    return vec3_create(c*v.x - s*v.y, s*v.x + c*v.y, v.z);
}

Vec3 rotate_euler(Vec3 v, Vec3 rot) {
    v = rotate_x(v, rot.x);
    v = rotate_y(v, rot.y);
    v = rotate_z(v, rot.z);
    return v;
}

float clamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

bool intersect_sphere_sphere(Vec3 p1, float r1, Vec3 p2, float r2) {
    float d = vec3_length(vec3_sub(p1, p2));
    return d < (r1 + r2);
}

bool intersect_sphere_aabb(Vec3 c, float r, Vec3 box_center, Vec3 h) {
    Vec3 d = vec3_sub(c, box_center);

    float dx = fmaxf(fabsf(d.x) - h.x, 0.0f);
    float dy = fmaxf(fabsf(d.y) - h.y, 0.0f);
    float dz = fmaxf(fabsf(d.z) - h.z, 0.0f);

    float dist2 = dx*dx + dy*dy + dz*dz;
    return dist2 < r*r;
}

bool intersect_sphere_cylinder(Vec3 c, float r,
                               Vec3 cyl_pos,
                               float cyl_r, float cyl_hh)
{
    // horizontal distance (XZ)
    float dx = c.x - cyl_pos.x;
    float dz = c.z - cyl_pos.z;
    float dist_xz = sqrtf(dx*dx + dz*dz);

    float dy = fabsf(c.y - cyl_pos.y);

    bool hit_radial = dist_xz < (r + cyl_r);
    bool hit_height = dy < (r + cyl_hh);

    return hit_radial && hit_height;
}

bool check_intersect(Vec3 center, float radius, ObjBounds* objs, int count) {
    float margin = radius + 20.0f;

    // Wall check
    if (center.x < margin || center.x > (555.0f - margin)) return true;
    if (center.z < margin || center.z > (555.0f - margin)) return true;

    for (int i = 0; i < count; i++) {
        ObjBounds* o = &objs[i];

        bool hit = false;

        switch (o->type) {
        case OBJ_SPHERE:
            hit = intersect_sphere_sphere(center, radius, o->pos, o->radius);
            break;

        case OBJ_CUBE:
            hit = intersect_sphere_aabb(center, radius, o->pos, o->half_size);
            break;

        case OBJ_CYLINDER:
            hit = intersect_sphere_cylinder(
                center, radius,
                o->pos,
                o->cyl_radius,
                o->cyl_half_height
            );
            break;
        }

        if (hit) return true;
    }
    return false;
}

void scene_add_cube(Scene* scene, Vec3 center, Vec3 size, Vec3 rotation, Material mat) {
    Vec3 h = vec3_scale(size, 0.5f);

    // Local space vertices
    Vec3 v[8] = {
        vec3_create(-h.x, -h.y, -h.z), // 0
        vec3_create( h.x, -h.y, -h.z), // 1
        vec3_create( h.x,  h.y, -h.z), // 2
        vec3_create(-h.x,  h.y, -h.z), // 3
        vec3_create(-h.x, -h.y,  h.z), // 4
        vec3_create( h.x, -h.y,  h.z), // 5
        vec3_create( h.x,  h.y,  h.z), // 6
        vec3_create(-h.x,  h.y,  h.z)  // 7
    };

    // Rotate + translate
    for (int i = 0; i < 8; i++) {
        v[i] = rotate_euler(v[i], rotation);
        v[i] = vec3_add(v[i], center);
    }

    // Faces (CCW from outside)
    int f[12][3] = {
        // Back (-Z)
        {0, 2, 1},
        {0, 3, 2},

        // Front (+Z)
        {4, 5, 6},
        {4, 6, 7},

        // Left (-X)
        {0, 4, 7},
        {0, 7, 3},

        // Right (+X)
        {1, 2, 6},
        {1, 6, 5},

        // Bottom (-Y)
        {0, 1, 5},
        {0, 5, 4},

        // Top (+Y)
        {3, 7, 6},
        {3, 6, 2}
    };

    for (int i = 0; i < 12; i++) {
        scene_add_triangle(scene,
            v[f[i][0]],
            v[f[i][1]],
            v[f[i][2]],
            mat
        );
    }
}

void scene_add_cylinder(Scene* scene, Vec3 pos, float radius, float height, int segments, Material mat) {
    Vec3 top_center = vec3_add(pos, vec3_create(0, height * 0.5f, 0));
    Vec3 bottom_center = vec3_sub(pos, vec3_create(0, height * 0.5f, 0));

    float angle_step = 2.0f * 3.14159265f / segments;

    for (int i = 0; i < segments; i++) {
        float angle0 = i * angle_step;
        float angle1 = (i + 1) * angle_step;

        Vec3 top0 = vec3_add(top_center, vec3_create(radius * cos(angle0), 0, radius * sin(angle0)));
        Vec3 top1 = vec3_add(top_center, vec3_create(radius * cos(angle1), 0, radius * sin(angle1)));
        Vec3 bottom0 = vec3_add(bottom_center, vec3_create(radius * cos(angle0), 0, radius * sin(angle0)));
        Vec3 bottom1 = vec3_add(bottom_center, vec3_create(radius * cos(angle1), 0, radius * sin(angle1)));

        // Side rectangles as two triangles
        scene_add_triangle(scene, bottom0, top1, bottom1, mat);
        scene_add_triangle(scene, bottom0, top0, top1, mat);

        // Top cap
        scene_add_triangle(scene, top_center, top1, top0, mat);

        // Bottom cap
        scene_add_triangle(scene, bottom_center, bottom1, bottom0, mat);
    }
}

SceneWithCamera* create_cornell_box(uint64_t seed, float aspect) {
    RNG rng;
    rng_init(&rng, seed);

    Scene* scene = scene_create();

    // Material dasar
    Material white = material_lambertian(vec3_create(0.73f, 0.73f, 0.73f));
    Material red   = material_lambertian(vec3_create(0.65f, 0.05f, 0.05f));
    Material green = material_lambertian(vec3_create(0.12f, 0.45f, 0.15f));

    float light_intensity = rng_float_range(&rng, 12.0f, 18.0f);
    Material light = material_emissive(vec3_scale(vec3_create(1,1,1), light_intensity));

    // Helper function untuk generate random material
    Material generate_random_material(RNG* rng) {
        float mat_type = rng_float(rng);

        if (mat_type < 0.35f) {
            // Glass/Dielectric (35%)
            float ior = rng_float_range(rng, 1.3f, 1.9f);
            return material_dielectric(ior);
        }
        else if (mat_type < 0.70f) {
            // Metal (35%)
            Vec3 albedo = vec3_create(
                rng_float_range(rng, 0.6f, 1.0f),
                rng_float_range(rng, 0.5f, 0.95f),
                rng_float_range(rng, 0.4f, 0.9f)
            );
            float roughness = rng_float_range(rng, 0.0f, 0.3f);
            return material_metal(albedo, roughness);
        }
        else if (mat_type < 0.90f) {
            // Lambertian/Diffuse (20%)
            Vec3 albedo = vec3_create(
                rng_float_range(rng, 0.1f, 0.9f),
                rng_float_range(rng, 0.1f, 0.9f),
                rng_float_range(rng, 0.1f, 0.9f)
            );
            return material_lambertian(albedo);
        }
        else {
            // Emissive (10% - dim untuk tidak overpower scene)
            Vec3 color = vec3_create(
                rng_float_range(rng, 0.5f, 1.0f),
                rng_float_range(rng, 0.5f, 1.0f),
                rng_float_range(rng, 0.5f, 1.0f)
            );
            float intensity = rng_float_range(rng, 1.0f, 3.0f);
            return material_emissive(vec3_scale(color, intensity));
        }
    }

    float size = 555.0f;

    // ===== Walls =====
    scene_add_triangle(scene, vec3_create(0,0,0), vec3_create(size,0,0), vec3_create(size,0,size), white);
    scene_add_triangle(scene, vec3_create(0,0,0), vec3_create(size,0,size), vec3_create(0,0,size), white);
    scene_add_triangle(scene, vec3_create(0,size,0), vec3_create(size,size,size), vec3_create(size,size,0), white);
    scene_add_triangle(scene, vec3_create(0,size,0), vec3_create(0,size,size), vec3_create(size,size,size), white);
    scene_add_triangle(scene, vec3_create(0,0,size), vec3_create(size,0,size), vec3_create(size,size,size), white);
    scene_add_triangle(scene, vec3_create(0,0,size), vec3_create(size,size,size), vec3_create(0,size,size), white);
    scene_add_triangle(scene, vec3_create(0,0,0), vec3_create(0,0,size), vec3_create(0,size,size), green);
    scene_add_triangle(scene, vec3_create(0,0,0), vec3_create(0,size,size), vec3_create(0,size,0), green);
    scene_add_triangle(scene, vec3_create(size,0,0), vec3_create(size,size,0), vec3_create(size,size,size), red);
    scene_add_triangle(scene, vec3_create(size,0,0), vec3_create(size,size,size), vec3_create(size,0,size), red);

    // ===== Light =====
    float light_size = 130.0f;
    float jitter = rng_float_range(&rng, -20.0f, 20.0f);
    float lx0 = (size - light_size) * 0.5f + jitter;
    float lx1 = lx0 + light_size;
    float lz0 = (size - light_size) * 0.5f - jitter;
    float lz1 = lz0 + light_size;
    float ly  = size - 0.01f;

    scene_add_triangle(scene, vec3_create(lx0, ly, lz0), vec3_create(lx1, ly, lz0), vec3_create(lx1, ly, lz1), light);
    scene_add_triangle(scene, vec3_create(lx0, ly, lz0), vec3_create(lx1, ly, lz1), vec3_create(lx0, ly, lz1), light);

    // Define zones untuk random placement
    typedef struct {
        float x_min, x_max;
        float z_min, z_max;
    } Zone;

    Zone zones[3] = {
        // Left
        {90, 180, 120, 430},
        // Center
        {240, 315, 120, 430},
        // Right
        {375, 465, 120, 430}
    };

    // Shuffle zones untuk random assignment
    int zone_indices[3] = {0, 2, 1};
    for (int i = 2; i > 0; i--) {
        int j = (int)(rng_float(&rng) * (i + 1));
        int temp = zone_indices[i];
        zone_indices[i] = zone_indices[j];
        zone_indices[j] = temp;
    }

    // Tentukan urutan prioritas: kiri (0) atau kanan (2) dulu, lalu sisi lain, lalu tengah (1)
    int preferred_side = (rng_float(&rng) < 0.5f) ? 0 : 2; // 0 = Left, 2 = Right
    int other_side = (preferred_side == 0) ? 2 : 0;
    int zone_order[3] = { preferred_side, other_side, 1 }; // last = center

    // ===== Objects with prioritized zones and materials =====
    ObjBounds objs[MAX_OBJS];
    int count = 0;

    // Helper lambda-style: coba tempatkan satu objek dengan callback pembuatan
    // (di C tanpa lambda, kita lakukan manual per objek, tapi pola sama)

    // Sphere - coba zone sesuai prioritas
    {
        bool placed = false;
        for (int zi = 0; zi < 3 && !placed; zi++) {
            Zone zone = zones[zone_order[zi]];
            int tries = 0;
            while (tries < MAX_TRIES) {
                float r = rng_float_range(&rng, 90, 130);  // radius
                float x = rng_float_range(&rng, zone.x_min, zone.x_max);
                float z = rng_float_range(&rng, zone.z_min, zone.z_max);

                x += rng_float_range(&rng, -ZONE_JITTER, ZONE_JITTER);
                z += rng_float_range(&rng, -ZONE_JITTER, ZONE_JITTER);

                x = clamp(x, zone.x_min, zone.x_max);
                z = clamp(z, zone.z_min, zone.z_max);

                Vec3 pos = vec3_create(x, r, z);
                if (!check_intersect(pos, r, objs, count)) {
                    Material mat = generate_random_material(&rng);
                    scene_add_sphere(scene, pos, r, mat);
                    objs[count] = (ObjBounds){
                        .type = OBJ_SPHERE,
                        .pos = pos,
                        .radius = r
                    };
                    count++;
                    placed = true;
                    break;
                }
                tries++;
            }
            // Jika ditempatkan, jangan coba zona berikutnya
        }
    }

    // Cube - coba zone sesuai prioritas
    {
        bool placed = false;
        for (int zi = 0; zi < 3 && !placed; zi++) {
            Zone zone = zones[zone_order[zi]];
            int tries = 0;
            while (tries < MAX_TRIES) {
                float cube_size = rng_float_range(&rng, 130, 180);
                float height = rng_float_range(&rng, 130, 500); // tinggi Y
                Vec3 size_cube = vec3_create(cube_size, height, cube_size);
                Vec3 rotation = vec3_create(
                    0, // pitch
                    rng_float_range(&rng, -0.8f, 0.8f), // yaw
                    0  // roll
                );
                float r = cube_size * 0.866f; // bounding radius
                float x = rng_float_range(&rng, zone.x_min, zone.x_max);
                float z = rng_float_range(&rng, zone.z_min, zone.z_max);

                x += rng_float_range(&rng, -ZONE_JITTER, ZONE_JITTER);
                z += rng_float_range(&rng, -ZONE_JITTER, ZONE_JITTER);

                x = clamp(x, zone.x_min, zone.x_max);
                z = clamp(z, zone.z_min, zone.z_max);

                Vec3 pos = vec3_create(x, cube_size * 0.5f, z);
                if (!check_intersect(pos, r, objs, count)) {
                    Material mat = generate_random_material(&rng);
                    scene_add_cube(scene, pos, size_cube, rotation, mat);
                    objs[count] = (ObjBounds){
                        .type = OBJ_CUBE,
                        .pos = pos,
                        .half_size = vec3_scale(size_cube, 0.5f)
                    };
                    count++;
                    placed = true;
                    break;
                }
                tries++;
            }
        }
    }

    // Cylinder - coba zone sesuai prioritas
    {
        bool placed = false;
        for (int zi = 0; zi < 3 && !placed; zi++) {
            Zone zone = zones[zone_order[zi]];
            int tries = 0;
            while (tries < MAX_TRIES) {
                float cyl_r = rng_float_range(&rng, 65, 90);
                float cyl_h = rng_float_range(&rng, 200, 500);
                float x = rng_float_range(&rng, zone.x_min, zone.x_max);
                float z = rng_float_range(&rng, zone.z_min, zone.z_max);

                x += rng_float_range(&rng, -ZONE_JITTER, ZONE_JITTER);
                z += rng_float_range(&rng, -ZONE_JITTER, ZONE_JITTER);

                x = clamp(x, zone.x_min, zone.x_max);
                z = clamp(z, zone.z_min, zone.z_max);

                Vec3 pos = vec3_create(x, cyl_h * 0.5f, z);
                float r = fmax(cyl_r, cyl_h * 0.5f);
                if (!check_intersect(pos, r, objs, count)) {
                    Material mat = generate_random_material(&rng);
                    scene_add_cylinder(scene, pos, cyl_r, cyl_h, 256, mat);
                    objs[count] = (ObjBounds){
                        .type = OBJ_CYLINDER,
                        .pos = pos,
                        .cyl_radius = cyl_r,
                        .cyl_half_height = cyl_h * 0.5f
                    };
                    count++;
                    placed = true;
                    break;
                }
                tries++;
            }
        }
    }

    scene->ambient_light = vec3_create(0,0,0);

    Camera* cam = camera_create(
        vec3_create(278, 278, -762),
        vec3_create(278, 278, 0),
        vec3_create(0, 1, 0),
        40.0f, aspect, 0.0f, 10.0f
    );

    SceneWithCamera* result = malloc(sizeof(SceneWithCamera));
    result->scene = scene;
    result->camera = cam;

    return result;
}