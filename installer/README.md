# 3DMM Reborn Windows installer

This folder contains the installer definition and the maintainer-side packaging
script for **3DMM-Reborn-Setup-<version>.exe**.

## What players get

Players should only ever need to download and run the finished
`3DMM-Reborn-Setup.exe`. They do **not** need PowerShell, Inno Setup, a
compiler, or any other packaging tool. Those are build-machine details and
must never appear in player installation instructions.

## Current limitation

The installer packages an already-built application. It does not compile the
legacy 3D Movie Maker source. The repository's original build uses historical
Visual C++ 2.0-era makefiles, and the modern OpenGL renderer CI is not a
complete application build. The source file tree identifies `utest.exe` as
the application executable, but a verified, runnable build and its complete
runtime payload have not yet been produced by this repository's CI.

For that reason, there is not yet a genuine setup executable to publish.
Packaging only the renderer or source files would create an installer that
does not install a working movie-making application.

## Maintainer packaging

The maintainer/build pipeline supplies the packaging compiler and stages the
complete application folder. No player should be asked to install these tools.

Once a complete payload exists, it must contain `utest.exe`, all required
runtime DLLs, and the runtime data/assets in the relative folder layout the
application expects. Only legally redistributable runtime files may be
included.

The packaging script can then be run by a maintainer:

```powershell
.\installer\build-installer.ps1 `
  -PayloadDirectory "C:\Build\3DMM-Reborn" `
  -MainExecutable "utest.exe" `
  -Version "0.1.0"
```

The resulting setup file is placed in `dist\installer\`. Before release,
test installation, launching, uninstallation, and a clean-machine run.
