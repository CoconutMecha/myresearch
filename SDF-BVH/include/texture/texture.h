//2026-1-26 ÎÆÀíÄ£¿é
#ifndef TEXTURE_TEXTURE_H
#define TEXTURE_TEXTURE_H
#include "vec3.h"

class texture
{
    public:
        texture(){}
        virtual vec3 texture_value(float u, float v, vec3 p)const = 0; 
};

#endif