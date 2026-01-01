#ifndef SCENES_H
#define SCENES_H

#include "pathtracer.h"

typedef struct {
    Scene* scene;
    Camera* camera;
} SceneWithCamera;

SceneWithCamera* create_cornell_box(uint64_t seed, float aspect);

#endif // SCENES_H