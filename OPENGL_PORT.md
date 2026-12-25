# OpenGL 3.3 renderer port

This branch targets Windows and OpenGL 3.3 Core. The original renderer is
BRender; its data model is used throughout the engine, so replacing it requires
a backend migration rather than changing a library include.

## Initial shader assets

- `SRC/ENGINE/OPENGL/MOVIE3D.VERT`: blends previous/current animation samples
  using a fractional interpolation value, transforms positions and normals,
  and passes world-space data to the fragment shader.
- `SRC/ENGINE/OPENGL/MOVIE3D.FRAG`: smooth per-fragment ambient, diffuse and
  specular lighting. Legacy material coefficients can be mapped to the
  ambient/diffuse/specular uniforms.

These shader files are groundwork only. They are not yet loaded by the
application, and the application is not yet switched away from BRender.

## Required integration work

1. Add a Windows OpenGL context and loader to the application startup/shutdown
   path, with a 3.3 Core context and a valid function loader.
2. Introduce renderer-owned mesh, material, texture, camera and light resources.
   Convert BRender model vertices/faces and material/light records into those
   resources while preserving the existing movie file format.
3. Replace BRender calls in BODY, MODL, MTRL, BKGD and SCENE with backend calls.
   Keep BRender types out of the new renderer interface.
4. Add fractional-time actor sampling. The actor route already interpolates
   spatially between route points in ACTOR::_GetXyzFromRtel; playback currently
   advances its actor state by whole movie frames. The new sampling path must
   evaluate a fractional frame without mutating the editor's authoritative
   frame/event state.
5. Connect the fractional sample to the renderer and populate previous/current
   vertex data (or interpolate actor transforms) before drawing.
6. Update the legacy Visual C++ 2.0 build setup to a modern Windows toolchain,
   add OpenGL loader/build dependencies, and verify the complete application.

## Compatibility constraints

- Preserve the existing movie and scene file formats.
- Preserve the editor's exact recorded route points and event timing.
- Keep the current BRender path available until the OpenGL path can render
  complete scenes and pass playback/editing regression tests.

### CPU interpolation helper

The engine build now includes `OPENGLMATH.CPP` / `OPENGLMATH.H`. This BRender-independent helper blends previous/current vertex positions and normals, clamps the interpolation factor, and normalises the blended normal for lighting. It does not alter ACTR playback state or scene events. The GLSL vertex shader remains the intended GPU path; this helper provides a deterministic CPU-side equivalent for buffer preparation and tests. It is not yet wired into the live viewport.
