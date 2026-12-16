
HOW TO RUN glfwExample.cpp (make sure your in src or you can edit it to work from buildVCPKG)
    cd buildVCPKG
    cmake ..
    cmake --build .
    src\Debug\glfwExample.exe

    WASD to move camera around

To display an OBJ model, export the mesh from Blender as Wavefront (.obj)
with normals and UVs enabled. Keep the matching .mtl file beside the OBJ.
Put it at OpenGL\assets\Magikarp.obj to have glfwExample find it automatically,
or pass its path as the first argument:

    OpenGL\Debug\glfwExample.exe "C:\path\to\Magikarp.obj"

The OBJ is centered and scaled above a tiered pedestal with a floor and
backdrop. OBJ diffuse colors and PNG diffuse textures from the matching MTL
file are supported. Convert other texture formats to PNG before using the OBJ.

The Difference between OpenGL and Ray Tracing is that there is a lack of shadows and also the spheres colors look different. The OpenGL one looks more vibrant compared to the Ray Tracer which looks more dull
