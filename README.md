RenderTron 9000 (or `RT9k` for short) is a toy OpenGL 3.3 forward renderer that loads GLTF files.
It's designed to be cross-platform and usable on very low-end hardware. The minimum spec test machine
has been a 2012 ThinkPad X220t, with 8GB of RAM and Intel integrated graphics. RT9K makes heavy use
of common OpenGL extensions to use many GL 4.0+ features (like DSA) on old hardware that's limited to GL 3.3.

It also has an extremely simplified version of a brush-based map system (i.e. maps made of primitive textured boxes).
There's a custom file format (`.fmap`) for the map data, which also defines directional lights and portals.

<img width="2558" height="1438" alt="screen-2026-12-08-22-56-57" src="https://github.com/user-attachments/assets/a99308d7-3c7b-40a0-9097-79ebce20b38b" />
<img width="2558" height="1438" alt="screen-2026-12-08-22-55-02" src="https://github.com/user-attachments/assets/d660e620-d9a0-43d2-9f5e-8b79e923cfd4" />


# Features
- Portals
- Simple map system, with some clunky keybinds to manipulate and add brushes
- Optional simplified FXAA, with the ability to switch to MSAA
- Cascaded shadow mapping from 1 directional light (3 cascades, configurable in shader code)
- Zero overdraw via a depth pre-pass
- Phong lighting with normal maps
- CPU frustum culling (via AABBs generated on startup)
- Support for a wide variety of texture formats
  - The preferred format is Basis Universal KTX2, as it's the only way to export compressed textures with GLTF in Blender
  - The next best is BCn compressed textures in DDS format
  - PNG is supported as a fallback, but they're significantly slower to load and use more memory
- There's some working code for vertex skinning, but it's not exposed and GLTF animations aren't implemented


# Render Pipeline
The overall rendering process looks like this:
- Run CPU frustum culling & sort objects by depth (specifically for the shadow map camera transform)
- Render shadow cascades to a special wide texture
  - This is done with an ordinary loop of scene draws, not the more efficient multi viewport method (because the target min spec machine doesn't have geometry shaders)
- Run CPU frustum culling & sort objects by depth (for the ordinary camera transform, used for all future draws)
- Depth pre pass (depth only render to eliminate overdraw)
- Render portal quads to the depth buffer and stencil buffer (different stencil values are written for portal entrances and exits)
- Phong-lit forward render pass, with normal mapping and sampling the shadow map
  - The portal areas are not rendered to because of the stencil test
- 2 more full scene forward passes, for the entrance & exit of each portal
  - The separate stencil values for the entrance & exit ensure that the correct ends of the portals are rendered to
  - Note there is no frustum culling or sorting for this new view transform
  - The shadow mapping is currently broken inside portals
- Optionally run the simplified FXAA pass
