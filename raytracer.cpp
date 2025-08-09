#include <iostream>
#include "parser.h"
#include "ppm.h"
#include <cmath>
using namespace std;
typedef unsigned char RGB[3];
constexpr double epsilon = 1e-6;


struct Ray
{
    parser::Vec3f origin;
    parser::Vec3f direction;
    Ray() : origin(parser::Vec3f(0.0f, 0.0f, 0.0f)), direction(parser::Vec3f(0.0f, 0.0f, 0.0f)) {}
    Ray(const parser::Vec3f& origin_val, const parser::Vec3f& direction_val)
            : origin(origin_val), direction(direction_val) {}
    void setOrigin(parser::Vec3f o){
        origin=o;
    }
} ;

struct Intersection
{
    parser::Vec3f normal;
    parser::Vec3f intersectionPoint;
    parser::Vec3i pixel;
    parser::Material material;

    Intersection()
            : normal(parser::Vec3f(0.0f, 0.0f, 0.0f)),
              intersectionPoint(parser::Vec3f(0.0f, 0.0f, 0.0f)),
              pixel(parser::Vec3i(0, 0, 0)),
              material() {}

    Intersection(const parser::Vec3f& normal_val, const parser::Vec3f& intersectionPoint_val,
                 const parser::Vec3i& pixel_val, const parser::Material& material_val)
            : normal(normal_val), intersectionPoint(intersectionPoint_val),
              pixel(pixel_val), material(material_val) {}

    void setPixel(const parser::Vec3i& newPixel) {
        pixel = newPixel;
    }
    void setIntersectionPoint(const parser::Vec3f& ip){
        intersectionPoint=ip;
    }
    void setMaterial(const parser::Material mat){
        material=mat;
    }
    void setNormal(const parser::Vec3f& n){
        normal=n;
    }
};

enum class Selector {
    NONE,
    SPHERE,
    TRIANGLE,
    MESH
};
struct CachedCameraData {
    parser::Vec3f m, u, q;
    float stepX, stepY;
};



parser::Vec3f add(parser::Vec3f a, parser::Vec3f b)
{
    parser::Vec3f result=parser::Vec3f(a.x+b.x,a.y+b.y,a.z+b.z);
    return result;
}

parser::Vec3f multSc(parser::Vec3f v, float s)
{
    parser::Vec3f r=parser::Vec3f(v.x*s,v.y*s,v.z*s);
    return r;
}
float multDot(parser::Vec3f a, parser::Vec3f b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}



parser::Vec3f multiplyVectorComponents(const parser::Vec3i& vec1,const parser::Vec3f &vec2){
    parser::Vec3f tmpVec =parser::Vec3f(vec1.x*vec2.x,vec1.y*vec2.y,vec1.z*vec2.z) ;
    return tmpVec;
}

parser::Vec3f calculateDeltaVector(parser::Vec3f rayDirection, parser::Vec3f rayOrigin, float sphereRadius, parser::Vec3f sphereCenter) {
    parser::Vec3f oc = rayOrigin - sphereCenter;

    float a = multDot(rayDirection, rayDirection);
    float b = 2.0f * multDot(rayDirection, oc);
    float c =  multDot(oc, oc) - sphereRadius * sphereRadius;
    return parser::Vec3f(a,b,c);
}

float calculateMatrixDeterminant(parser::Vec3f col1, parser::Vec3f col2,parser::Vec3f col3) {
    float a = col1.x, d = col1.y, g = col1.z;
    float b = col2.x, e = col2.y, h = col2.z;
    float c = col3.x, f = col3.y, i = col3.z;

    return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
}

float calculateNominator(float x, float y)
{
    return x/y;
}

float squaredDistance(const parser::Vec3f& vec) {
    return vec.x * vec.x + vec.y * vec.y + vec.z * vec.z;
}

parser::Vec3f multCross(parser::Vec3f a, parser::Vec3f b)
{
    parser::Vec3f result = parser::Vec3f(a.y * b.z - b.y * a.z, b.x*a.z-a.x*b.z, a.x*b.y-b.x*a.y);
    return result;
}

parser::Vec3f normalizeVec3f(const parser::Vec3f &vec) {

    double lengthSquared = vec.x * vec.x + vec.y * vec.y + vec.z * vec.z;

    if (lengthSquared > 0.0) {
        double invLength = 1.0 / std::sqrt(lengthSquared);
        return parser::Vec3f(vec.x * invLength, vec.y * invLength, vec.z * invLength);
    }

    // Return a zero vector if the length is zero
    return parser::Vec3f(0.0f, 0.0f, 0.0f);
}


// Call once per camera to populate data for ray generation
CachedCameraData cacheCameraData(const parser::Camera &cam) {
    CachedCameraData data;
    data.m = add(cam.position, multSc(cam.gaze, cam.near_distance));
    data.u = normalizeVec3f(multCross(cam.gaze, cam.up));
    data.q = add(data.m, add(multSc(cam.up, cam.near_plane.w), multSc(data.u, cam.near_plane.x)));

    data.stepX = (cam.near_plane.y - cam.near_plane.x) / cam.image_width;
    data.stepY = (cam.near_plane.w - cam.near_plane.z) / cam.image_height;
    return data;
}

Ray generateRay(const parser::Camera &cam, int i, int j, const CachedCameraData &cachedData)
{
    Ray ray;
    ray.setOrigin(cam.position);

    float su = (i + 0.5f) * cachedData.stepX;
    float sv = (j + 0.5f) * cachedData.stepY;

    parser::Vec3f s = add(cachedData.q, add(multSc(cachedData.u, su), multSc(cam.up, -sv)));
    ray.direction = normalizeVec3f(s - cam.position);
    return ray;
}

float sphereIntersection(const parser::Vec3f& rayDir, const parser::Vec3f &rayoR, const parser::Sphere& sphere, const parser::Scene& scene)
{
    parser::Vec3f abc=calculateDeltaVector(rayDir,rayoR, sphere.radius,scene.vertex_data[sphere.center_vertex_id-1]);
    float delta= abc.y * abc.y- 4.0f * abc.x * abc.z;
    delta = delta < 0 ? -1 : sqrt(delta) ;
    if (delta>=0) {
        float root1, root2;
        root1 = (-abc.y + delta) / (2*abc.x);
        root2 = (-abc.y - delta) / (2*abc.x);
        if (root1<root2){
            return root1;
        }
        return root2;
    }
    return -1;
}

//todo scene kullanılmamış, is it necessary tekrar bak
float pointLightIntersection( const Ray &ray, const parser::Vec3f &center) {
    constexpr float radius = 0.1f;

    parser::Vec3f abc = calculateDeltaVector(ray.direction,ray.origin,radius, center);
    float delta= abc.y * abc.y- 4.0f * abc.x * abc.z;
    if (delta>=0) {
        float root1, root2;
        root1 = (-abc.y + delta) / (2*abc.x);
        root2 = (-abc.y - delta) / (2*abc.x);
        if (root1<root2){
            return root1;
        }
        return root2;
    }
    return -1;
}

float triangleIntersection(const parser::Scene &scene, const Ray &ray, const parser::Triangle &triangle) {

    parser::Vec3f triA = scene.vertex_data[triangle.indices.v0_id - 1];
    parser::Vec3f triB = scene.vertex_data[triangle.indices.v1_id - 1];
    parser::Vec3f triC = scene.vertex_data[triangle.indices.v2_id - 1];

    parser::Vec3f edgeAB = triA - triB;
    parser::Vec3f edgeAC = triA - triC;
    parser::Vec3f originToA = triA - ray.origin;

    parser::Vec3f rayDirection(ray.direction.x, ray.direction.y, ray.direction.z);
    parser::Vec3f a_o( originToA.x,  originToA.y, originToA.z);
    parser::Vec3f a_b(edgeAB.x,  edgeAB.y, edgeAB.z);
    parser::Vec3f a_c(edgeAC.x,  edgeAC.y, edgeAC.z);

    float nominator_B= calculateMatrixDeterminant(a_o, a_c, rayDirection);
    float nominator_G = calculateMatrixDeterminant(a_b, a_o, rayDirection);
    float nominator_T= calculateMatrixDeterminant(a_b, a_c, a_o);
    float area= calculateMatrixDeterminant(a_b,a_c, rayDirection);

    parser::Vec3f bgt=parser::Vec3f(calculateNominator(nominator_B,area),calculateNominator(nominator_G,area),
                                    calculateNominator(nominator_T,area));

    bool cond1 = (bgt.x >= -epsilon);
    bool cond2 = (bgt.y >= -epsilon);
    bool cond3 = ((bgt.x + bgt.y) <= 1 + epsilon);

    if (cond1 && cond2 && cond3) {
        return bgt.z;
    }
    return -1;
}


parser::Vec3f findIntensity(const parser::Vec3f &intersectionPoint, const parser::PointLight &pointLight) {

    parser::Vec3f directionToLight = pointLight.position - intersectionPoint;
    float rSquared = squaredDistance(directionToLight);
    if (rSquared != 0.0f) {
        return {pointLight.intensity.x / rSquared,
                     pointLight.intensity.y / rSquared,
                     pointLight.intensity.z / rSquared};
    }
    return {0.0f, 0.0f, 0.0f};

}


parser::Vec3f findDiffuse(const Intersection &intersection, const parser::PointLight &pointLight, const parser::Vec3f &irradiance) {
    parser::Vec3f W_i = normalizeVec3f(pointLight.position - intersection.intersectionPoint);
    //todo: refactor cos and if part
    double cos = multDot(intersection.normal,W_i);
    if(cos < 0 + epsilon) cos = 0;
    return intersection.material.diffuse * (irradiance * cos);
}


parser::Vec3f findSpecular(const Intersection &intersection, const Ray &ray, const parser::Vec3f &irradiance, const parser::Vec3f &plPosition) {

    parser::Vec3f W_o = ray.origin - intersection.intersectionPoint;
    parser::Vec3f normalized_W_o = normalizeVec3f(W_o);

    parser::Vec3f W_i = plPosition - intersection.intersectionPoint;
    parser::Vec3f normalized_W_i = normalizeVec3f(W_i);

    parser::Vec3f h = add(normalized_W_i , normalized_W_o);
    parser::Vec3f normalized_h = normalizeVec3f(h);

    //todo : refactor cos part
    double cos_alpha = multDot(normalized_h, intersection.normal );
    cos_alpha = std::max(cos_alpha, 0 + epsilon);

    double specularFactor = std::pow(cos_alpha, intersection.material.phong_exponent);
    return  (irradiance * specularFactor) * intersection.material.specular ;
}


bool isShadow(const parser::Vec3f &plPosition, const Intersection &intersection,const parser::Scene &scene) {

    Ray shadow;
    shadow.direction = normalizeVec3f(plPosition - intersection.intersectionPoint);
    shadow.origin = add(intersection.intersectionPoint , intersection.normal * scene.shadow_ray_epsilon);

    float tLight = pointLightIntersection( shadow, plPosition);

    for (const auto &triangle : scene.triangles) {
        if (double t = triangleIntersection(scene, shadow, triangle); t >= 0 && t <= tLight) {
            return true;  // Shadow
        }
    }

    for (const auto &mesh : scene.meshes) {
        for (const auto &face : mesh.faces) {
            parser::Triangle tmp_triangle;
            tmp_triangle.indices = face;
            if (double t = triangleIntersection(scene, shadow, tmp_triangle); t <= tLight && t >= 0 ) {
                return true;  // Shadow
            }
        }
    }

    for (const auto &sphere : scene.spheres) {
        if (double t = sphereIntersection( shadow.direction, shadow.origin, sphere, scene); t <= tLight && t >= 0 ) {
            return true;  // Shadow
        }
    }
    return false;  // No shadow
}

Ray calculateMirror(const parser::Scene &scene, const parser::Vec3f &rayDirection, const Intersection &intersection) {
    parser::Vec3f incidentDirection = -rayDirection;
    parser::Vec3f reflectionDirection = normalizeVec3f(add(rayDirection , intersection.normal * (2.0f * multDot(intersection.normal, incidentDirection))));
    Ray reflectedRay= Ray( add(intersection.intersectionPoint , intersection.normal * scene.shadow_ray_epsilon),reflectionDirection);
    return reflectedRay;
}

void sendRayToSpheres(const Ray& ray, const std::vector<parser::Sphere>& allSpheres, const parser::Scene& scene, float& t, Selector& selector, int& indexSphere) {
    float tmp_val;
    for (int i = 0; i < allSpheres.size(); ++i) {
        tmp_val = sphereIntersection(ray.direction,ray.origin, allSpheres[i], scene);
        if (t < 0 && tmp_val > 0) {
            t = tmp_val;
            selector = Selector::SPHERE;
            indexSphere = i;
        } else if (tmp_val > 0 && t > 0 && tmp_val < t) {
            t = std::min(t, tmp_val);
            selector = Selector::SPHERE;
            indexSphere = i;
        }
    }
    //return tmp_val;
}

float sendRayToTriangles(const Ray& ray, const std::vector<parser::Triangle>& allTriangles, const parser::Scene& scene, float& t, Selector& selector, int& indexTriangle) {
    float tmp_val;
    for (int i = 0; i < allTriangles.size(); ++i) {
         tmp_val= triangleIntersection(scene, ray, allTriangles[i]);
        if (t < 0 && tmp_val > 0) {
            t = tmp_val;
            selector = Selector::TRIANGLE;
            indexTriangle = i;
        } else if (tmp_val > 0 && t > 0 && tmp_val < t) {
            t = std::min(t, tmp_val);
            selector = Selector::TRIANGLE;
            indexTriangle = i;
        }
    }
    return t;
}


void sendRayToMeshes(const Ray& ray, const std::vector<parser::Mesh>& allMeshes, const parser::Scene& scene, float& t, Selector& selector, int& indexMesh, int& faceIndex) {
    for (int i = 0; i < allMeshes.size(); ++i) {
        for (int j = 0; j < allMeshes[i].faces.size(); ++j) {
            parser::Triangle tmp_triangle;
            tmp_triangle.setIndices(allMeshes[i].faces[j].v0_id, allMeshes[i].faces[j].v1_id, allMeshes[i].faces[j].v2_id);

            float tmp_val = triangleIntersection(scene, ray, tmp_triangle);
            if (t < 0 && tmp_val > 0) {
                t = tmp_val;
                selector = Selector::MESH;
                indexMesh = i;
                faceIndex = j;
            } else if (tmp_val > 0 && t > 0 && tmp_val < t) {
                t = std::min(t, tmp_val);
                selector = Selector::MESH;
                indexMesh = i;
                faceIndex = j;
            }
        }
    }
}



Intersection sendRay(int recursion_number, parser::Scene const &scene, Ray const &ray){
    Intersection intersection;
    intersection.setPixel(scene.background_color);
    float t = -1;

    vector<parser::Sphere> allSpheres = scene.spheres;
    vector<parser::Triangle> allTriangles = scene.triangles;
    vector<parser::Mesh> allMeshes = scene.meshes;

    int indexSphere = 0, indexTriangle = 0, indexMesh = 0;

    Selector selector = Selector::NONE;
    int faceIndex = 0;


    // Send ray to spheres
    selector = Selector::NONE;
    indexSphere = -1;
    sendRayToSpheres(ray, allSpheres, scene, t, selector, indexSphere);

    // Send ray to triangles
    indexTriangle = -1;
    sendRayToTriangles(ray, allTriangles, scene, t, selector, indexTriangle);

    //Send ray to Meshes
    indexMesh = -1;
    faceIndex = -1;
    sendRayToMeshes(ray, allMeshes, scene, t, selector, indexMesh, faceIndex);

    if(t<0)
    {
        if(recursion_number>0)
        {
            intersection.setPixel(parser::Vec3i());
            return intersection;
        }
        return intersection;
    }

    intersection.setIntersectionPoint(add(ray.origin , ray.direction*t));

    if(selector == Selector::SPHERE){  // selector:0 sphere
        intersection.setMaterial(scene.materials[allSpheres[indexSphere].material_id-1]);
        intersection.setNormal(normalizeVec3f(intersection.intersectionPoint - scene.vertex_data[allSpheres[indexSphere].center_vertex_id - 1]));
    }

    if(selector == Selector::TRIANGLE){

        intersection.setMaterial(scene.materials[allTriangles[indexTriangle].material_id-1]);
        //todo: try to write a constructor for that
        parser::Vec3f triangle_a = scene.vertex_data[allTriangles[indexTriangle].indices.v0_id-1];
        parser::Vec3f triangle_b = scene.vertex_data[allTriangles[indexTriangle].indices.v1_id-1];
        parser::Vec3f triangle_c = scene.vertex_data[allTriangles[indexTriangle].indices.v2_id-1];
        intersection.setNormal(normalizeVec3f(multCross(triangle_b-triangle_a,triangle_c-triangle_a)));
    }

    // mesh intersection
    if(selector == Selector::MESH){

        parser::Triangle tmp_triangle;
        intersection.setMaterial(scene.materials[allMeshes[indexMesh].material_id-1]);
        tmp_triangle.indices = allMeshes[indexMesh].faces[faceIndex];

        parser::Vec3f triangle_a = scene.vertex_data[allMeshes[indexMesh].faces[faceIndex].v0_id-1];
        parser::Vec3f triangle_b = scene.vertex_data[allMeshes[indexMesh].faces[faceIndex].v1_id-1];
        parser::Vec3f triangle_c = scene.vertex_data[allMeshes[indexMesh].faces[faceIndex].v2_id-1];

        intersection.setNormal(normalizeVec3f(multCross(triangle_b-triangle_a,triangle_c-triangle_a)));
    }

    parser::Vec3f color= parser::Vec3f();
    for (int j = 0; j < scene.point_lights.size(); ++j) {
        bool check_shadow = isShadow(scene.point_lights[j].position, intersection, scene);
        if(!check_shadow ) {
            parser::Vec3f irradiance = findIntensity(intersection.intersectionPoint, scene.point_lights[j]);
            parser::Vec3f diffuse = findDiffuse(intersection, scene.point_lights[j], irradiance);
            parser::Vec3f specular = findSpecular(intersection, ray, irradiance, scene.point_lights[j].position);
            color = add(color , add(diffuse,  specular));
        }
    }

    color = add( color ,(intersection.material.ambient * scene.ambient_light));
    if (intersection.material.is_mirror && recursion_number < scene.max_recursion_depth) {
        Ray mirrorRay = calculateMirror(scene, ray.direction, intersection);
        Intersection mirrored_hit = sendRay((recursion_number + 1), scene, mirrorRay);
        color =  add(color, multiplyVectorComponents(mirrored_hit.pixel , intersection.material.mirror));
    }

    parser::Vec3i temp = parser::Vec3i(static_cast<int>(std::round(color.x)),
                       static_cast<int>(std::round(color.y)),
                       static_cast<int>(std::round(color.z)));
    intersection.setPixel(temp);

    return intersection;


}


int main(int argc, char* argv[])
{
    // Sample usage for reading an XML scene file
    parser::Scene scene;

    scene.loadFromXml(argv[1]);

    // The code below creates a test pattern and writes
    // it to a PPM file to demonstrate the usage of the
    // ppm_write function.
    //
    // Normally, you would be running your ray tracing
    // code here to produce the desired image.

    //find the number of meshes, triangles and spheres


    const RGB BAR_COLOR[8] =
    {
        { 255, 255, 255 },  // 100% White
        { 255, 255,   0 },  // Yellow
        {   0, 255, 255 },  // Cyan
        {   0, 255,   0 },  // Green
        { 255,   0, 255 },  // Magenta
        { 255,   0,   0 },  // Red
        {   0,   0, 255 },  // Blue
        {   0,   0,   0 },  // Black
    };

    for (int i = 0; i < scene.cameras.size(); ++i) {

        int width = scene.cameras[i].image_width;
        int height = scene.cameras[i].image_height;
        CachedCameraData cachedData = cacheCameraData(scene.cameras[i]);
        unsigned char* image = new unsigned char [width * height * 3];

        int j = 0;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                Ray ray = generateRay(scene.cameras[i], x, y, cachedData);
                Intersection intersection = sendRay(0, scene,ray);
                if(intersection.pixel.x!= 0){

                }
                image[j++] = min(max(intersection.pixel.x, 0), 255);
                image[j++] = min(max(intersection.pixel.y, 0), 255);
                image[j++] = min(max(intersection.pixel.z, 0), 255);
            }
        }
        //todo: burayı değiştir submitlemeden
        write_ppm(( scene.cameras[i].image_name).c_str(), image, width, height);


    }




}
