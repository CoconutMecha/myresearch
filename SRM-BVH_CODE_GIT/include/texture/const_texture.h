//2026-1-26 ¹Ì¶¨ÑÕÉ«ÎÆÀí
#ifndef TEXTURE_CONST_TEXTURE_H
#define TEXTURE_CONST_TEXTURE_H
#include "texture.h"

class const_texture:public texture
{
    public:
        const_texture(){}
        const_texture(vec3 c):color(c){}
        virtual vec3 texture_value(float u, float v, vec3 p)const; 

        vec3 color;
};

vec3 const_texture::texture_value(float u, float v, vec3 p)const
{
    return color;
} 

#endif