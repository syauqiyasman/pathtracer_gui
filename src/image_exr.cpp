#define TINYEXR_IMPLEMENTATION
#include "tinyexr.h"
#include "image_exr.h"

void image_save_exr(const Image* img, const char* filename) {
    int width  = img->width;
    int height = img->height;

    float* data = (float*)malloc(sizeof(float) * width * height * 3);
    if (!data) {
        fprintf(stderr, "Out of memory while saving EXR\n");
        return;
    }

    for (int i = 0; i < width * height; i++) {
        data[i * 3 + 0] = img->pixels[i].x; // R (linear)
        data[i * 3 + 1] = img->pixels[i].y; // G
        data[i * 3 + 2] = img->pixels[i].z; // B
    }

    const char* err = NULL;

    int ret = SaveEXR(
        data,
        width,
        height,
        3,
        TINYEXR_PIXELTYPE_FLOAT, // <-- INI WAJIB
        filename,
        &err
    );

    if (ret != TINYEXR_SUCCESS) {
        fprintf(stderr, "EXR save error: %s\n", err ? err : "unknown");
        if (err) FreeEXRErrorMessage(err);
    }

    free(data);
}
