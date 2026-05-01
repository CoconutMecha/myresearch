//2026-1-3  简单相机
//2026-1-13 相机变换优化
//2026-1-21 相机增加时间序列
#ifndef CAMERAH
#define CAMERAH
#include <ray.h>

class camera
{
    vec3 lower_left_corner;
    vec3 horizontal;//水平偏移量
    vec3 vertical;//垂直偏移量
    vec3 origin;
    vec3 u,v,w;
    float len_radius;//光圈半径

    //add:引入时间轴
    float time0; //时间轴起点
    float time1; //时间轴终点
    
    public:
        //add:增加时间参数
        //1.默认相机，正对着物体
        //默认时间轴0.0-1.0
        camera():lower_left_corner(vec3(-2.0, -1.0, -1.0)),horizontal(vec3(4.0, 0.0, 0.0)), vertical(vec3(0.0, 2.0, 0.0)), origin(vec3(0.0, 0.0, 0.0)),time0(0.0),time1(1.0){};
        //2.可调垂直视场角的相机
        camera(float vfov,float aspect,float t0,float t1)//垂直视场角，图像宽高比（aspect ratio）
        {
            //转换为弧度
            float rand_theta = vfov * M_PI / 180;
            float height = 2 * tan(rand_theta / 2);
            float width = height * aspect;
            this->lower_left_corner = vec3(-width/2,-height/2,-1);
            this->horizontal = vec3(width, 0.0, 0.0);
            this->vertical = vec3(0.0, height, 0.0);
            this->origin = vec3(0.0, 0.0, 0.0);

            //不涉及光圈
            this->len_radius=0.0f;
            //时间轴初始化
            this->time0 = t0;
            this->time1 = t1;
        }
        //3.可自由活动的相机
        //相机位置，观测点，相机上向量（始终向上），垂直视场角，图像宽高比（aspect ratio）
        //起始点为相机的位置
         camera(vec3 look_from, vec3 look_at, vec3 vup ,float vfov, float aspect,float t0,float t1):
         origin(look_from),time0(t0),time1(t1)
         {
            //w：w位于lookat的反方向
            this->w = unit_vector(origin - look_at);
            //u垂直于v和vup构成的平面,此处注意叉乘方向
            this->u = unit_vector(cross(vup,w));
            //v垂直于uw平面
            this->v = cross(w,u);
            //与之前相同，根据视场角求宽高
            float rand_theta = vfov * M_PI / 180;
            float height = 2 * tan(rand_theta / 2);
            float width = height * aspect;
            this->horizontal = width*u;
            this->vertical = height*v;
            //根据uvw求当前位置视平面的左下角
            this->lower_left_corner = origin - w - u * width/2 - v * height/2;

            //不涉及光圈
            this->len_radius=0.0f;
         }

         //4.含有焦距和景深的相机 后两个参数是光圈和 焦距（倍数）
        camera(vec3 look_from, vec3 look_at, vec3 vup ,float vfov, float aspect, float aperture, float focus_dist,float t0,float t1):origin(look_from),time0(t0),time1(t1)
        {
            this->len_radius = aperture/2;
            this->w = unit_vector(origin - look_at);
            this->u = unit_vector(cross(vup,w));
            this->v = cross(w,u);
            float rand_theta = vfov * M_PI / 180;
            float height = 2 * tan(rand_theta / 2);
            float width = height * aspect;
            this->horizontal = focus_dist*width*u;
            this->vertical = focus_dist*height*v;
            this->lower_left_corner = origin - w * focus_dist - u * focus_dist * width/2 - v * focus_dist * height/2;
        }
        ray get_ray(float s, float t)
        {
            //add:当前时间位置
            float time = this->time0 + (this->time1 - this->time0) * drand48();

            if(this->len_radius==0.0f)
                return ray(origin, lower_left_corner + s*horizontal + t*vertical - this->origin,time);
            else
                {
                    vec3 rd = this->len_radius * random_in_unit_disk();//实际圆盘上的随机点
                    vec3 offset = u*rd.x() + v*rd.y();
                    return ray(origin+offset, lower_left_corner + s*horizontal + t*vertical - this->origin - offset,time);
                }
        }
};

#endif