---
name: games-c-dev
description: Pure C game development using Raylib, SDL2, SDL3, software rasterization, 2D/3D math, physics, frame pacing, and hardware-accelerated graphics.
---

# Game Development in Pure C

## Core Frameworks & Approaches
- **Raylib**: Lightweight, simple pure C game library. Ideal for rapid prototyping, 2D/3D graphics, audio, and font rendering.
- **SDL2 / SDL3**: Cross-platform low-level multimedia library providing raw windowing, input events, OpenGL/Vulkan contexts, and direct audio queues.
- **Software Rasterizer**: Pure C frame-buffer rendering from scratch (Bresenham line algorithm, barycentric triangle rasterization, depth buffer / z-buffer).

## Fundamental Architecture
```c
int main(void) {
    init_engine();
    while (running) {
        process_input();
        update_game_state(delta_time);
        render_frame();
        cap_framerate(60.0f);
    }
    cleanup_engine();
    return 0;
}
```

## Best Practices
- Fixed timestep physics loop with variable rendering interpolation.
- Structure of Arrays (SoA) for cache-friendly Entity Component Systems (ECS).
- Spatial partitioning (quadtrees / bounding volume hierarchies) for collision detection.
