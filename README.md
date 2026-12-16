# Endless Procedural Grassland in OpenGL
Repository for the Computer Graphics course project - performant Ghost of Tsushima style grass with different LOD techniques in a procedurally generated environment using OpenGL.

## Controls
WASD, Space - Movement

Mouse - Look around

G - Toggle grass rendering

T - Toggle tesselation

V - Toggle Flycam/Walkcam

J - Toggle between pixel noise and rendered far-away grass
 
## Building
CMake is used as the build system and vcpkg for package management.

Make sure you have the `VCPKG_ROOT` path set. 

To make a Windows build using Ninja (which you will need to install), run the following commands 
```sh
cmake --preset build-config-win
cmake --build --preset win-build
``` 
You will need to enable Developer Mode in Windows settings so that CMake can make the symlink to `compile_commands.json`. 

The binary will be at `build/Endless_Grassland.exe`

To make a Unix (Linux) build, run the following commands 
```sh
cmake --preset build-config-unix
cmake --build --preset unix-build
``` 

The binary will be at `build/Endless_Grassland`

To make a release, add a tag and push it to origin (replace X-s with version numbers)
```sh
git tag vX.X
git push origin vX.X
```
After this a github action should run that builds it and adds the binaries under releases