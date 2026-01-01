#include "render.h"
#include <onnxruntime_c_api.h>
#include <stdio.h>
#include <stdlib.h>
#include <float.h>
#include <math.h>

#define C 10
#define H 512
#define W 512

void render_deep_learning(const Scene* scene, const Camera* camera, const RenderSettings* settings, Image* output) {
    // Create intermediate AOV images
    Image* noisy   = image_create(W, H);
    Image* albedo  = image_create(W, H);
    Image* normal  = image_create(W, H);
    Image* depth   = image_create(W, H);

    // Render main and AOV passes
    render_parallel(scene, camera, settings, noisy);
    render_aov_parallel(scene, camera, albedo, RENDER_ALBEDO);
    render_aov_parallel(scene, camera, normal, RENDER_NORMAL);
    render_aov_parallel(scene, camera, depth, RENDER_DEPTH);

    // Log-scale depth
    float eps = 1e-6f;
    float logmin = FLT_MAX, logmax = -FLT_MAX;
    for (uint32_t i = 0; i < W * H; i++) {
        depth->pixels[i].x = logf(depth->pixels[i].x + eps);
        if (depth->pixels[i].x < logmin) logmin = depth->pixels[i].x;
        if (depth->pixels[i].x > logmax) logmax = depth->pixels[i].x;
    }
    for (uint32_t i = 0; i < W * H; i++) {
        depth->pixels[i].x = (depth->pixels[i].x - logmin) / (logmax - logmin + eps);
    }

    // Pack input tensor [1, C, H, W] NCHW
    float* input = malloc(sizeof(float) * C * H * W);

    int idx = 0;

    // 1) noisy (3 channels)
    for (int c = 0; c < 3; c++) {
        for (uint32_t i = 0; i < W * H; i++) {
            if (c == 0) input[idx++] = noisy->pixels[i].x;
            if (c == 1) input[idx++] = noisy->pixels[i].y;
            if (c == 2) input[idx++] = noisy->pixels[i].z;
        }
    }
    image_destroy(noisy);

    // 2) albedo (3 channels)
    for (int c = 0; c < 3; c++) {
        for (uint32_t i = 0; i < W * H; i++) {
            if (c == 0) input[idx++] = albedo->pixels[i].x;
            if (c == 1) input[idx++] = albedo->pixels[i].y;
            if (c == 2) input[idx++] = albedo->pixels[i].z;
        }
    }
    image_destroy(albedo);

    // 3) normal (3 channels)
    for (int c = 0; c < 3; c++) {
        for (uint32_t i = 0; i < W * H; i++) {
            if (c == 0) input[idx++] = normal->pixels[i].x;
            if (c == 1) input[idx++] = normal->pixels[i].y;
            if (c == 2) input[idx++] = normal->pixels[i].z;
        }
    }
    image_destroy(normal);

    // 4) depth (1 channel)
    for (uint32_t i = 0; i < W * H; i++) {
        input[idx++] = depth->pixels[i].x;
    }
    image_destroy(depth);

    // ONNX Runtime
    const OrtApi* ort = OrtGetApiBase()->GetApi(ORT_API_VERSION);
    OrtEnv* env = NULL;
    OrtSessionOptions* session_options = NULL;
    OrtSession* session = NULL;

    ort->CreateEnv(ORT_LOGGING_LEVEL_WARNING, "denoiser", &env);
    ort->CreateSessionOptions(&session_options);
    ort->CreateSession(env, "denoiser.onnx", session_options, &session);

    int64_t input_shape[4] = {1, C, H, W};
    OrtMemoryInfo* mem_info = NULL;
    ort->CreateCpuMemoryInfo(OrtArenaAllocator, OrtMemTypeDefault, &mem_info);

    OrtValue* input_tensor = NULL;
    ort->CreateTensorWithDataAsOrtValue(
        mem_info,
        input,
        sizeof(float) * 1 * C * H * W,
        input_shape,
        4,
        ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,
        &input_tensor
    );

    const char* input_names[] = {"input"};
    const char* output_names[] = {"output"};
    OrtValue* output_tensor = NULL;

    ort->Run(session, NULL, input_names, (const OrtValue* const*)&input_tensor, 1, output_names, 1, &output_tensor);

    // Ambil data tensor NCHW
    float* output_data = NULL;
    ort->GetTensorMutableData(output_tensor, (void**)&output_data);

    for (uint32_t y = 0; y < H; y++) {
        for (uint32_t x = 0; x < W; x++) {
            uint32_t idx = y * W + x;
            output->pixels[idx] = vec3_create(
                output_data[0 * H * W + idx],  // R
                output_data[1 * H * W + idx],  // G
                output_data[2 * H * W + idx]   // B
            );
        }
    }

    free(input);
    ort->ReleaseValue(input_tensor);
    ort->ReleaseValue(output_tensor);
    ort->ReleaseMemoryInfo(mem_info);
    ort->ReleaseSession(session);
    ort->ReleaseSessionOptions(session_options);
    ort->ReleaseEnv(env);
}