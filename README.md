
# roulette

An attempt to create a roulette game from zero using `Vulkan`, `ImGui` and `GLFW`.

[![Alpha release][badge status]][alpha]

## Compile

To build this project you need `Vulkan SDK`, `ImGui`, `GLFW` and `stb`,\
either provided by your OS or built manually.

Development is done on Debian system and the steps on it are simple:

```bash
sudo apt install build-essential
sudo apt install libvulkan-dev
sudo apt install libglfw3-dev
sudo apt install libimgui-dev
sudo apt install vulkan-utility-libraries-dev
sudo apt install glslc
sudo apt install libvulkan-memory-allocator-dev
sudo apt install vulkan-validationlayers
```

In `.vscode` directory there are numerous compile, link and debug tasks to build,\
which can be executed from `Terminal -> Run Task...`

First you need to compile shaders, then build the precompiled header and finally run
default build task.

To execute the game `Run -> Run Without Debugging`

To debug game put some breakpoints and select `Run -> Start Debugging` instead

Let suggested VSCode extensions install for good coding experience.\
They're suggeted when you open repo root with VSCode.

No tests at all were done on Windows or Mac, but with a bit of tweaks it should work.

## Coding reference

- [Vulkan docs](https://docs.vulkan.org/spec/latest/chapters/introduction.html)
- [ImGui](https://github.com/ocornut/imgui)
- [Dear ImGui explorer](https://pthom.github.io/imgui_explorer/?lib=imgui)
- [GLFW docs](https://www.glfw.org/docs/latest/)
- [stb](https://github.com/nothings/stb)

[alpha]: https://en.wikipedia.org/wiki/Software_release_life_cycle#Alpha "What is alpha software? - Wikipedia"
[badge status]: https://img.shields.io/static/v1?label=Status&message=Alpha&color=gold&style=plastic
