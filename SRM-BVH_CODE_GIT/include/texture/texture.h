// include/texture/texture.h
#ifndef TEXTURE_TEXTURE_H
#define TEXTURE_TEXTURE_H
#include "vec3.h"

class texture
{
public:
    texture() {}
    virtual ~texture() = default; // 建议新增：避免通过基类指针释放子类时出问题
    virtual vec3 texture_value(float u, float v, vec3 p) const = 0;
};

#endif