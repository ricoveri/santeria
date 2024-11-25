## Setup

## Requirements

- cmake
- vcpkg (bundled)

### Install dependencies

See: https://www.spinicist.org.uk/posts/vcpkg-part1/

#### Bootstrap `vcpkg`

```powershell
cd .\vcpkg\
.\bootstrap-vcpkg.bat
cd ..
```

that's it: `vcpkg` is ready to go!

#### About `CMake`

`CMake` needs `CMAKE_TOOLCHAIN_FILE` variable for it to be able to work alongside `vcpkg`

example:

```
cmake -B build/ -S . -GNinja -DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake
```

Anyways, I've added that variable on `.vscode/settings.json`, meaning that when I configure/build
this project, it should work "out of the box" ... not sure at this point to be honest

NOTE TO SELF: try this project in a Linux VM
