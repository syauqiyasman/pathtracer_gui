#ifndef RENDER_H
#define RENDER_H

#include "pathtracer.h"
#include "camera.h"

void render_aov_parallel(
    const Scene* scene,
    const Camera* camera,
    Image* output,
    RenderMode mode
);

void render_deep_learning(
    const Scene* scene,
    const Camera* camera,
    const RenderSettings* settings,
    Image* output
);

#endif