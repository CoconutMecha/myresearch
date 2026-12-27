#ifndef TEXTURE_TEXTURE_H
#define TEXTURE_TEXTURE_H
#include "vec3.h"

class texture
{
public:
    texture() {}
    virtual ~texture() = default; // Virtual destructor for safe deletion through base-class pointers.
    virtual vec3 texture_value(float u, float v, vec3 p) const = 0;
};

#endif