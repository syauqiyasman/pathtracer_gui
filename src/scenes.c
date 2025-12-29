#include "scenes.h"
#include "random.h"
#include <math.h>

#define MAX_OBJS 10
#define MAX_TRIES 100

typedef struct {
    Vec3 pos;
    float radius;
} ObjBounds;

bool check_intersect(Vec3 center, float radius, ObjBounds* objs, int count) {
    // Check wall boundaries
    float margin = radius + 20.0f;
    if (center.x < margin || center.x > (555.0f - margin)) return true;
    if (center.z < margin || center.z > (555.0f - margin)) return true;

    // Check other objects
    for (int i = 0; i < count; i++) {
        float dist = vec3_length(vec3_sub(center, objs[i].pos));
        if (dist < (radius + objs[i].radius + 30.0f)) return true; // Add spacing
    }
    return false;
}

void scene_add_cube(Scene* scene, Vec3 pos, Vec3 size, Material mat) {
    Vec3 p0 = vec3_sub(pos, vec3_scale(size, 0.5f)); // Center the cube
    Vec3 p1 = vec3_add(p0, vec3_create(size.x, 0, 0));
    Vec3 p2 = vec3_add(p0, vec3_create(size.x, size.y, 0));
    Vec3 p3 = vec3_add(p0, vec3_create(0, size.y, 0));
    Vec3 p4 = vec3_add(p0, vec3_create(0, 0, size.z));
    Vec3 p5 = vec3_add(p0, vec3_create(size.x, 0, size.z));
    Vec3 p6 = vec3_add(p0, vec3_create(size.x, size.y, size.z));
    Vec3 p7 = vec3_add(p0, vec3_create(0, size.y, size.z));

    // Front
    scene_add_triangle(scene, p0, p1, p2, mat);
    scene_add_triangle(scene, p0, p2, p3, mat);

    // Back
    scene_add_triangle(scene, p5, p4, p7, mat);
    scene_add_triangle(scene, p5, p7, p6, mat);

    // Left
    scene_add_triangle(scene, p4, p0, p3, mat);
    scene_add_triangle(scene, p4, p3, p7, mat);

    // Right
    scene_add_triangle(scene, p1, p5, p6, mat);
    scene_add_triangle(scene, p1, p6, p2, mat);

    // Top
    scene_add_triangle(scene, p3, p2, p6, mat);
    scene_add_triangle(scene, p3, p6, p7, mat);

    // Bottom
    scene_add_triangle(scene, p4, p5, p1, mat);
    scene_add_triangle(scene, p4, p1, p0, mat);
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
        scene_add_triangle(scene, bottom0, bottom1, top1, mat);
        scene_add_triangle(scene, bottom0, top1, top0, mat);

        // Top cap
        scene_add_triangle(scene, top_center, top0, top1, mat);

        // Bottom cap
        scene_add_triangle(scene, bottom_center, bottom1, bottom0, mat);
    }
}

Scene* create_cornell_box(uint64_t seed) {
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

    Zone zones[6] = {
        {80, 220, 80, 220},      // Zone 0: Front-left
        {200, 360, 80, 220},     // Zone 1: Front-center
        {335, 475, 80, 240},     // Zone 2: Front-right
        {80, 220, 280, 450},     // Zone 3: Back-left
        {200, 360, 280, 450},    // Zone 4: Back-center
        {335, 475, 280, 450}     // Zone 5: Back-right
    };

    // Shuffle zones untuk random assignment
    int zone_indices[6] = {0, 1, 2, 3, 4, 5};
    for (int i = 5; i > 0; i--) {
        int j = (int)(rng_float(&rng) * (i + 1));
        int temp = zone_indices[i];
        zone_indices[i] = zone_indices[j];
        zone_indices[j] = temp;
    }

    // ===== Objects with randomized zones and materials =====
    ObjBounds objs[MAX_OBJS];
    int count = 0;

    // Sphere - Random zone
    {
        Zone zone = zones[zone_indices[0]];
        int tries = 0;
        while (tries < MAX_TRIES) {
            float r = rng_float_range(&rng, 65, 95);
            Vec3 pos = vec3_create(
                rng_float_range(&rng, zone.x_min, zone.x_max),
                r,
                rng_float_range(&rng, zone.z_min, zone.z_max)
            );
            if (!check_intersect(pos, r, objs, count)) {
                Material mat = generate_random_material(&rng);
                scene_add_sphere(scene, pos, r, mat);
                objs[count].pos = pos;
                objs[count].radius = r;
                count++;
                break;
            }
            tries++;
        }
    }

    // Cube - Random zone
    {
        Zone zone = zones[zone_indices[1]];
        int tries = 0;
        while (tries < MAX_TRIES) {
            float cube_size = rng_float_range(&rng, 90, 130);
            Vec3 size_cube = vec3_create(cube_size, cube_size, cube_size);
            float r = cube_size * 0.866f;
            Vec3 pos = vec3_create(
                rng_float_range(&rng, zone.x_min, zone.x_max),
                cube_size * 0.5f,
                rng_float_range(&rng, zone.z_min, zone.z_max)
            );
            if (!check_intersect(pos, r, objs, count)) {
                Material mat = generate_random_material(&rng);
                scene_add_cube(scene, pos, size_cube, mat);
                objs[count].pos = pos;
                objs[count].radius = r;
                count++;
                break;
            }
            tries++;
        }
    }

    // Cylinder - Random zone
    {
        Zone zone = zones[zone_indices[2]];
        int tries = 0;
        while (tries < MAX_TRIES) {
            float cyl_r = rng_float_range(&rng, 45, 65);
            float cyl_h = rng_float_range(&rng, 140, 200);
            Vec3 pos = vec3_create(
                rng_float_range(&rng, zone.x_min, zone.x_max),
                cyl_h * 0.5f,
                rng_float_range(&rng, zone.z_min, zone.z_max)
            );
            float r = fmax(cyl_r, cyl_h * 0.5f);
            if (!check_intersect(pos, r, objs, count)) {
                Material mat = generate_random_material(&rng);
                scene_add_cylinder(scene, pos, cyl_r, cyl_h, 64, mat);
                objs[count].pos = pos;
                objs[count].radius = r;
                count++;
                break;
            }
            tries++;
        }
    }

    scene->ambient_light = vec3_create(0,0,0);
    return scene;
}