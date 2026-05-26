# Shader Wallpaper

A lightweight native Windows app that runs GLSL fragment shaders as your desktop wallpaper. No Electron, no runtime dependencies, no background services — a single `.exe` under 2MB.

![preview](preview.gif)

---

## Features

- **Shadertoy-compatible** — paste any `mainImage()` shader directly
- **Hot reload** — edit your `.glsl` file, save, wallpaper updates instantly
- **Local shader library** — drop `.glsl` files into the `shaders/` folder, they appear automatically
- **Near-zero overhead** — pure Win32 + OpenGL, pauses when a fullscreen app is detected
- **No install** — single portable `.exe`

---

## Uniforms

| Uniform | Type | Description |
|---|---|---|
| `iTime` | `float` | Seconds elapsed since shader loaded |
| `iResolution` | `vec2` | Screen resolution in pixels |
| `iMouse` | `vec2` | Cursor position in pixels |

Shader entry point follows Shadertoy convention:

```glsl
void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    // your code here
}
```

---

## Getting Started

### Download

Grab the latest `.exe` from [Releases](../../releases).

### Run

```
app.exe
```

The app starts immediately using `shaders/default.glsl`. A tray icon appears — right-click to switch shaders, pause, or quit.

### Add your own shader

1. Create a `.glsl` file in the `shaders/` folder
2. Write a standard `mainImage()` function
3. Right-click the tray icon → select your shader

Or just copy any shader from [Shadertoy](https://shadertoy.com) — most single-pass shaders work without modification.

---

## Building from Source

### Requirements

- Windows 10/11
- [MSYS2](https://msys2.org) with MinGW-w64

### Setup

```bash
# in MSYS2 UCRT64 terminal
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gdb make
```

### Build

```bash
mkdir build
g++ src/main.cpp -o build/shader-wallpaper.exe \
    -lopengl32 -lgdi32 -luser32 \
    -std=c++17 -mwindows -DUNICODE -D_UNICODE
```

### VSCode

Open the folder in VSCode and press `Ctrl+Shift+B`. The build task is already configured in `.vscode/tasks.json`.

---

## Project Structure

```
shader-wallpaper/
    src/
        main.cpp          — application entry point
    .vscode/
        tasks.json
        launch.json
    build/
        shaders/
            default.glsl      — active shader, hot-reloaded on save
    shader-wallpaper.exe
```

---

## Writing Shaders

Standard GLSL fragment shader with Shadertoy-compatible entry point. Full access to `iTime`, `iResolution`, and `iMouse`.

```glsl
void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;

    float d = abs(uv.y - 0.5);
    float glow = exp(-d * 3.0);
    float core = exp(-d * 80.0);

    vec3 col = vec3(0.0, 0.18, 0.07) * glow;
    col     += vec3(0.15, 0.85, 0.40) * core;

    fragColor = vec4(col, 1.0);
}
```

Paste any Shadertoy single-pass shader and it will run. Multi-pass shaders (Buffer A/B/C/D) are not supported.

---

## Performance

- Rendering pauses automatically when a fullscreen application is detected
- Default render cap: 60fps
- GPU memory footprint: one fullscreen quad + active shader program
- CPU usage at idle: ~0%

---

## Roadmap

- [ ] System tray with shader picker UI
- [ ] WorkerW injection — render behind desktop icons
- [ ] FPS cap configuration
- [ ] Multi-monitor support
- [ ] Bundled shader library

---

## License

MIT — do whatever you want with it.

---

## Acknowledgements

Shader examples in this repo reference techniques from:
- [Shadertoy](https://shadertoy.com) community
- [The Book of Shaders](https://thebookofshaders.com) by Patricio Gonzalez Vivo
- [Inigo Quilez](https://iquilezles.org)