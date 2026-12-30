# Compiling

To build this project you need `Vulkan SDK`, `ImGui`, `GLFW`, `miniaudio` and `stb`
libraries, either provided by your OS or built manually.

Development is done on Debian on which the steps are simple:

```bash
sudo apt install build-essential
sudo apt install glslc
sudo apt install libvulkan-dev
sudo apt install libglfw3-dev
sudo apt install libimgui-dev
sudo apt install libminiaudio-dev
sudo apt install vulkan-utility-libraries-dev
sudo apt install libvulkan-memory-allocator-dev
sudo apt install vulkan-validationlayers
```

In `.vscode` directory there are numerous compile, link and debug tasks to build,\
which can be executed from `Terminal -> Run Task...`

To build `Terminal -> Run Build Task` which does everything except precompiled header.

To execute the game `Run -> Run Without Debugging`

To debug game put some breakpoints and select `Run -> Start Debugging` instead.

Let suggested VSCode extensions install for good coding experience.\
They're suggeted when you open repo root with VSCode, if not install them manually,
they're listed in `.vscode/extensions.json`

No tests at all were done on Windows or Mac, but with a bit of tweaks it should work.
