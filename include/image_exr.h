#include "pathtracer.h"

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void image_save_exr(const Image* img, const char* filename);

#ifdef __cplusplus
}
#endif