# OpenGL Desert Battle Scene

A 3D interactive graphics application built with **C++** and **OpenGL (Core Profile)**.

The scene depicts an epic desert battle between **Rathalos** (from Monster Hunter), who has claimed the Great Pyramid, and **Azir** (from League of Legends), commanding his army of sand soldiers.

![Overview](images/overview.png)

---

## Project Goals

The primary objective is to demonstrate mastery of the **Programmable Graphics Pipeline**, avoiding deprecated OpenGL immediate-mode functions. The application focuses on GLSL shader manipulation to achieve complex visual effects including dynamic lighting, real-time shadows, and natural phenomenon simulation.

---

## Features

- **Free Camera (FPS)** — Explore the scene freely using keyboard and mouse
- **Day/Night Cycle** — Switches between warm sunlight and cool moonlight; shadows and fog adapt accordingly
- **Dynamic Shadows** — Real-time shadow mapping with PCF (Percentage Closer Filtering) for smooth shadow edges
- **Fire Particle System** — Rathalos breathes animated fire, implemented as a GPU particle system with a dedicated Fire Shader
- **Fog / Sandstorm** — Exponential fog synced with the day/night cycle
- **Cinematic Camera** — An automated rotating camera that sweeps across the entire scene
- **Visualization Modes** — Toggle between Solid, Wireframe, and Polygon modes
- **Dynamic Point Lights** — The Sun Disc and fire act as local light sources

---

## Controls

| Key | Action |
|-----|--------|
| `W` `A` `S` `D` | Move camera |
| `Mouse` | Look around (Pitch / Yaw) |
| `Left Shift` | Speed up camera movement |
| `Left Ctrl` | Toggle cinematic camera mode |
| `N` | Toggle Day / Night |
| `R` | Toggle Rathalos fire breath |
| `F` | Toggle Fog |
| `C` | Toggle No-clip (disable ground collision) |
| `T` | Cycle visualization modes: Solid → Wireframe → Polygon |

---

## Scene Objects

| Object | Description |
|--------|-------------|
| **Desert terrain** | Static sand ground plane |
| **Azir** | The general leading the army (League of Legends) |
| **Sand Soldiers** | Dynamically generated battalion of soldiers |
| **Rathalos** | The dragon perched atop the pyramid (Monster Hunter) |
| **Pyramid** | Replica of the Great Pyramid of Giza |
| **Sun Disc** | Azir's Eye of Horus — acts as a local point light |
| **Skybox** | Desert cubemap that adapts to the day/night cycle and fog state |

---

## Implementation Details

### Lighting — Blinn-Phong in World Space
All lighting calculations (surface normals, light positions, fragment positions) are performed in **World Space** to avoid visual artifacts that occur when computing in View Space, ensuring spatially consistent reflections independent of camera orientation.

### Shadow Mapping (Two-Pass Rendering)
1. **Pass 1** — Render the scene from the light's perspective to generate a depth map
2. **Pass 2** — Compare each fragment's depth against the depth map to determine occlusion

**PCF (Percentage Closer Filtering)** is applied to soften shadow edges on complex geometry.

### Fire Particle System
The fire effect is rendered as a GPU particle system entirely within the **Vertex Shader**. Each particle's lifecycle drives its position (gravity + pseudo-random dispersion) and color (white-hot → orange → dark red), using **additive blending** to simulate intense glow.

### Exponential Fog
Computed per-fragment based on distance from the camera:

---

## Build & Run

> **Requirements:** OpenGL 4.1+, GLFW, GLEW, GLM

```bash
# Clone the repository
git clone https://github.com/sao2004/Desert-Siege-OpenGL
cd Desert-Siege-OpenGL

# Build
mkdir build && cd build
cmake ..
make

# Run
./OpenGLProject
```

---

## Assets & References

- OpenGL Programming Guide (*The Red Book*), 8th Edition
- [Azir & Sand Soldiers](https://modelviewer.lol/model-viewer?id=268000) — modelviewer.lol
- [Desert Landscape](https://sketchfab.com/3d-models/desert-landscape-220c14d161e44e83be64f30f2034cf4b) — Sketchfab
- [Pyramid of Menkaure](https://sketchfab.com/3d-models/pyramid-of-menkaure-giza-pyramid-complexegypt-b03835b1723c4395a50d0a8c54861c6b) — Sketchfab
- [Rathalos](https://sketchfab.com/3d-models/rathalos-simple-rig-057bfb72918843859316c2795db76739) — Sketchfab
