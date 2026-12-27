#ifndef TEXTURE_IMAGE_TEXTURE_H
#define TEXTURE_IMAGE_TEXTURE_H

#include "texture/texture.h"
#include "vec3.h"
#include "image/stb_image.h"
#include <algorithm>
#include <iostream>
#include <cmath>

class image_texture : public texture {
public:
    image_texture() : data(nullptr), width(0), height(0), channels(0) {}

    explicit image_texture(const char* path) : data(nullptr), width(0), height(0), channels(0) {
        // Load texture pixels as three-channel RGB.
        data = stbi_load(path, &width, &height, &channels, 3);
        channels = 3;

        if (!data) {
            std::cerr << "[Image Texture] 加载失败: " << (path ? path : "(null)") << "\n";
            width = height = 0;
        } else {
            std::cout << "[Image Texture] 加载成功: " << path << " (" << width << "x" << height << ")\n";
        }
    }

    virtual ~image_texture() override {
        if (data) stbi_image_free(data);
        data = nullptr;
    }

    virtual vec3 texture_value(float u, float v, vec3 p) const override {
        (void)p;
        if (!data || width <= 0 || height <= 0) return vec3(0.5f, 0.5f, 0.5f);

        // Wrap texture coordinates into [0, 1).
        u = u - std::floor(u);
        v = v - std::floor(v);

        // Flip v to match top-left origin of image storage.
        v = 1.0f - v;

        int i = static_cast<int>(u * width);
        int j = static_cast<int>(v * height);
        i = std::clamp(i, 0, width - 1);
        j = std::clamp(j, 0, height - 1);

        const int idx = (j * width + i) * 3;
        const float scale = 1.0f / 255.0f;

        return vec3(
            scale * data[idx + 0],
            scale * data[idx + 1],
            scale * data[idx + 2]
        );
    }

private:
    unsigned char* data;
    int width, height;
    int channels;
};

#endif