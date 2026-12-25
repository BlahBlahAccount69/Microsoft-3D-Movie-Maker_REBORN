# 3DMM Reborn Windows installer

This folder contains the Inno Setup definition and packaging script for the
Windows installer, **3DMM-Reborn-Setup-<version>.exe**.

## Current limitation

The installer packages an already-built application. It does not compile the
legacy 3D Movie Maker source. The repository's original build uses the
historical Visual C++ 2.0-era makefiles, and the modern OpenGL renderer CI is
not a complete application build. Therefore, no ready-to-distribute installer
can be produced until a complete, runnable application build and its runtime
assets are staged.

## Build the installer

1. Build the application using the project's supported build environment.
2. Copy the complete distributable application folder into a staging folder.
   It must contain the main EXE, all required DLLs, and the runtime data/assets
   the program expects. Keep the expected relative folder layout.
3. Install Inno Setup 6 on the packaging machine.
4. Run from PowerShell:

   ```powershell
   .\\installer\\build-installer.ps1 `
     -PayloadDirectory "C:\\Build\\3DMM-Reborn" `
     -MainExecutable "utest.exe" `
     -Version "0.1.0"
   ```

   Replace `utest.exe` with the actual application executable produced by
   the build. The legacy repository's file-tree notes refer to `utest.exe`,
   but the current distributable executable name must be confirmed from the
   successful build.

The generated installer is placed in `dist\\installer\\`. It installs to
Program Files, creates a Start Menu shortcut, offers an optional desktop
shortcut, and offers to launch the application after installation.

## Important

- Do not put source code, compiler tools, or development-only files in the
  payload directory.
- Include only runtime files that may legally be redistributed.
- This script does not download dependencies or ask end users to install
  packaging tools.
- Test install, launch, uninstall, and a clean-machine run before publishing
  a release.
