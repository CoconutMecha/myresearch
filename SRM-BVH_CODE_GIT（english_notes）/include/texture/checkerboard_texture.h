#ifndef TEXTURE_CHECKERBOARD_TEXTURE_H
#define TEXTURE_CHECKERBOARD_TEXTURE_H
#include "texture.h"

class checkerboard_texture:public texture
{
    public:
        checkerboard_texture(){}
        checkerboard_texture(const texture *a, const texture *b):tex1(a),tex2(b){}
        virtual vec3 texture_value(float u, float v, vec3 p)const; 

        const texture * tex1; // Alternating checker textures selected by the sign of the 3D sine product
        const texture * tex2;
};

vec3 checkerboard_texture::texture_value(float u, float v, vec3 p)const
{
    float sine = sin(10*p.x()) * sin(10*p.y()) * sin(10*p.z());
    if(sine<0)  return tex1->texture_value(u,v,p);
    else return tex2->texture_value(u,v,p);
} 

#endif