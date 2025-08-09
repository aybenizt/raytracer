#ifndef __HW1__PARSER__
#define __HW1__PARSER__

#include <string>
#include <vector>
#include <cmath>

namespace parser
{
    //Notice that all the structures are as simple as possible
    //so that you are not enforced to adopt any style or design.


    struct Vec3f
    {
        float x, y, z;
        Vec3f() : x(0.0f), y(0.0f), z(0.0f) {}
        Vec3f(float x_val, float y_val, float z_val) : x(x_val), y(y_val), z(z_val) {}
    };


    inline Vec3f operator-(const Vec3f &v)
    {
        return Vec3f{-v.x, -v.y, -v.z};
    }
    inline Vec3f operator-(const Vec3f &v, const Vec3f &b)
    {
        return Vec3f{v.x - b.x, v.y - b.y, v.z - b.z};
    }

    inline Vec3f operator *(const Vec3f& v1,const Vec3f &v2){
        Vec3f tmpVec;
        tmpVec.x = v1.x*v2.x;
        tmpVec.y = v1.y*v2.y;
        tmpVec.z = v1.z*v2.z;

        return tmpVec;
    }
     inline Vec3f operator *(const Vec3f& v, const float &c){
        Vec3f tmpVec;
        tmpVec.x = v.x*c;
        tmpVec.y = v.y*c;
        tmpVec.z = v.z*c;

        return tmpVec;
    }

    struct Vec3i
    {
        int x, y, z;
        Vec3i() : x(0), y(0), z(0) {}
        Vec3i(int x_val, int y_val, int z_val) : x(x_val), y(y_val), z(z_val) {}
        Vec3i(float x_val, float y_val, float z_val)
                : x(static_cast<int>(round(x_val))),
                  y(static_cast<int>(round(y_val))),
                  z(static_cast<int>(round(z_val))) {}
    };

    struct Vec4f
    {
        float x, y, z, w;
    };

    struct Camera
    {
        Vec3f position;
        Vec3f gaze;
        Vec3f up;
        Vec4f near_plane;
        float near_distance;
        int image_width, image_height;
        std::string image_name;

    };

    struct PointLight
    {
        Vec3f position;
        Vec3f intensity;
    };

    struct Material
    {
        bool is_mirror;
        Vec3f ambient;
        Vec3f diffuse;
        Vec3f specular;
        Vec3f mirror;
        float phong_exponent;

        Material() = default;

    };

    struct Face
    {
        int v0_id;
        int v1_id;
        int v2_id;
    };

    struct Mesh
    {
        int material_id;
        std::vector<Face> faces;
    };

    struct Triangle
    {
        int material_id;
        Face indices;
        void setIndices(int v0, int v1, int v2) {
            indices.v0_id = v0;
            indices.v1_id = v1;
            indices.v2_id = v2;
        }
    };

    struct Sphere
    {
        int material_id;
        int center_vertex_id;
        float radius;
    };

    struct Scene
    {
        //Data
        Vec3i background_color;
        float shadow_ray_epsilon;
        int max_recursion_depth;
        std::vector<Camera> cameras;
        Vec3f ambient_light;
        std::vector<PointLight> point_lights;
        std::vector<Material> materials;
        std::vector<Vec3f> vertex_data;
        std::vector<Mesh> meshes;
        std::vector<Triangle> triangles;
        std::vector<Sphere> spheres;

        //Functions
        void loadFromXml(const std::string &filepath);
    };
}

#endif
