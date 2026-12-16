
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
