<h1 align="center">
  CS100433<br>
  Computer Graphics
  <br>
  <img src="https://raw.githubusercontent.com/catppuccin/catppuccin/main/assets/palette/macchiato.png" width="600px"/>
  <br>
</h1>

<div align="center">
  <p></p>
  <div align="center">
  </div>
  <br>
</div>

<h2 align="center">
    Lumina - Project 1
</h2>

## Motivation

Lumina is a client showcasing different light rendering techniques (Path Tracing, Rasterization).
It uses the Lumen Engine, an actor-model service-subscribe framework for rendering.


## The Goal of the project

The goal of the project is to build a real-time and fluid interactive GPU-rendered scene in OpenGL,
where:
- The architecture is highly modular and extensible with mods. Modules do not call each other
  directly: they publish and subscribe to typed topics on a shared bus, and can be attached or
  replaced at runtime.
- The scene follows the actor model. Actors own their state and exchange asynchronous messages
  only; a world ticks them in phases on a pool of worker threads and publishes an immutable
  snapshot for the renderer.
- The same scene can be rendered by path tracing or rasterization, and switched live from the
  console or a mod.

## The scope of the project

- All dependencies are locally managed (Nix, MSYS2).
- Native rendering on Linux macOS and Windows.
- OpenGL 4.6 scene populated by a Lua mod (`LuminaProps`).
- Two rendering techniques on the same geometry: path tracing (default) and rasterization.
- Environment with clouds, skybox, time.
- Live switch between them from the console or a script, plus live render settings.
- Actor-based scene ticking, typed service bus, native plugins, hot-reloaded mods.
- Console commands for controlling the scene and rendering technique.

Out of scope:
- Raster reflections of the scene (only the sky is reflected).
- Glass deflecting what is behind it.
- Networked play and replication.

## How to build

### If you are on `Linux`:

Install dependencies and build automatically using [**nix**](https://nixos.org/).
```bash
nix build
```

Or manually install dependencies (or use `nix develop`)
```bash
nix develop
```

Then create the build directories.
```bash
./Scripts/Linux/BuildMeson.bash
```

Now you can build the objects using Ninja:
```bash
ninja -C Build-Release
```

---

### If you are on `Windows`:

Install dependencies using [**PowerShell**](https://learn.microsoft.com/en-us/powershell/)
```bash
.\Scripts\Windows\Setup.ps1
```

Inside the PowerShell dev shell, you can create the build directories
```bash
.\Scripts\Windows\BuildMeson.ps1
```

Now you can build the objects using Ninja:
```bash
ninja -C Build-Release
```

---

## How to play

### Launch the client

Unix:
```bash
./Build-Release/ThirdParty/LumenEngine/Source/Meson/Private/Lumina
```

Windows:
```ps1
.\Build\ThirdParty\LumenEngine\Source\Meson\Private\Lumina.exe
```

There is multiple configuration available before launching, you can see each of them with flag `--help`.

### The dev console

The dev console is a Lua REPL that allows you to communicate with Lumen Engine's Runtime.<br>
Here are some quick commands to get you started:

Get the list of available services:
```lua
Lumen.List()
```

How to change the rendering technique:

```lua
Lume.Renderer.SetTechnique { Technique = "Raster" }
```

How to change the aliasing:
```lua
Lumen.Renderer.SetSettings { AntiAliasing = { Method = "MSAA", Samples = 8 } }
-- Expected: "None", "FXAA", "MSAA", "TAA"
```

How to interact with scene:

Attach the mod:
```lua
Lumen.Mod.Attach { Name = "LuminaProps" }
```

Then
```lua
-- See every props loaded:
Props
Props[ 1 ].Name
#Props

-- Respawn all or target prop
RespawnAll()
RespawnProp( "Gold" )

-- Remove all or target prop
RemoveProp( "Gold" )
ClearProps()

-- Create a prop:
AddProp {
    Name = "Ball",
    Primitive = { Shape = "Sphere", Size = { 1.0, 1.0, 1.0 } },
    Surface = { BaseColor = { 0.2, 0.6, 1.0 }, Roughness = 0.3 },
    Position = { 0.0, 0.5, 2.0 },
}
```

---


## Related CG techniques

- Path Tracing & the rendering equation: Monte Carlo integration of the light-transport
equation formulated by Kajiya [1] with Russian roulette path termination; we follow the
incremental approach of Shirley’s tutorial series for the baseline integrator [2]. Paths use
next-event estimation with multiple importance sampling over the sun and the emissive
triangles, and sample a BSDF with metal, dielectric, coat, diffuse and glass lobes.
- Geometry acceleration: the scene is flattened on the CPU into a BVH built with a binned
surface-area heuristic (median split as fallback), packed into 64-byte nodes and uploaded
as storage buffers; the GLSL tracer and a CPU reference query walk the same layout.
- Progressive refinement: When the camera and the light are static, samples accumulate into
a running average over four interleaved pixel slots. On movement, the slots are reprojected
and the history is capped to the new view or lighting; it is only discarded on scene,
projection, integrator or sky changes. Denoising uses an edge-stopping wavelet filter in
the demodulated lighting domain. This temporal amortization follows the progressive
estimation framework of Hachisuka [3].
- Rasterization: the same scene is also drawn by a raster pass with cascaded sun shadows,
cloud shadows, sky irradiance, emissive sphere lights, glass surfaces and MSAA, TAA or
FXAA. Both techniques share the BSDF, sky/cloud and display libraries, and the live
session can switch between them.
- Shaders: every GLSL program and shared include library lives in the `Shaders` module:
the path tracing kernels (trace, reproject, wavelet denoise, compose, present) and the
raster programs are complete stages there, loaded through the shader compiler at runtime.
- Concurrency model: scene actors follow the actor model of Hewitt, Bishop and Steiger [4]:
they own their state, receive bounded asynchronous messages through their mailbox, and are
ticked in phases on a fixed pool of world worker threads. Engine modules are decoupled by
a typed service bus (events, commands, requests).
- Language & Norm: C++26, Epic Game’s Unreal Engine coding norm [5].
- Dependencies: managed with Nix on Linux/macOS and with a portable MSYS2 UCRT64 toolchain
under `.win-env/` on Windows [6].

## References

1. J. T. Kajiya, "The Rendering Equation," SIGGRAPH '86, 1986, pp. 143–150.
https://dl.acm.org/doi/10.1145/15922.15902
2. P. Shirley, Ray Tracing in One Weekend (free online book). https://raytracing.github.io
3. T. Hachisuka, S. Ogaki, H. W. Jensen, "Progressive Photon Mapping," ACM Trans. Graph. 27(5), 2008.
https://dl.acm.org/doi/10.1145/1409060.1409083
4. C. Hewitt, P. Bishop, R. Steiger, "A Universal Modular ACTOR Formalism for Artificial Intelligence,"
IJCAI '73, 1973, pp. 235–245. https://dl.acm.org/doi/10.5555/1624775.1624804
5. Epic Game’s Unreal Engine coding standard. https://dev.epicgames.com/documentation/unrealengine/epic-cplusplus-coding-standard-for-unreal-engine
6. Nix. https://nixos.org/
