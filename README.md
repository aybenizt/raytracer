# Raytracer

A high-performance ray tracer written in C++. This project parses an XML scene file, loads the scene configuration, and renders it into an image (PPM format).

## Features

- Parses scenes from XML files (using TinyXML2)
- Supports triangle meshes
- Outputs images in PPM format
- Intersection handling for multiple geometry types
- Configurable via external scene files

## Project Structure

```
Makefile
parser.cpp / parser.h       # XML parsing and scene data structures
ppm.cpp / ppm.h             # PPM image output functions
raytracer.cpp               # Main ray tracing logic
tinyxml2.cpp / tinyxml2.h   # XML parsing library
```

## Building

This project uses a simple `Makefile`.

### Build with Make
```bash
make
```

### Build manually with g++
```bash
g++ -O3 -std=c++17 -o raytracer.exe *.cpp
```

The compiled executable will be named `raytracer.exe` (Windows) or `raytracer` (Linux/macOS).

## Running

The program expects a scene XML file as input.

```bash
./raytracer.exe scene.xml
```

If you don't provide a file, modify `raytracer.cpp` to hardcode a default path:

```cpp
scene.loadFromXml("path/to/scene.xml");
```

## Example XML Scene

```xml
<Scene>
    <BackgroundColor>0.0 0.0 0.0</BackgroundColor>
    <Camera>
        <Position>0.0 0.0 5.0</Position>
        <Gaze>0.0 0.0 -1.0</Gaze>
    </Camera>
    <Triangles>
        <!-- Define triangle vertices here -->
    </Triangles>
</Scene>
```

## Output

The rendered image will be saved as a `.ppm` file in the working directory.

## License

This project is unlicensed — feel free to adapt it for your own use.
