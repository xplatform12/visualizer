# Visualizer

Native Windows-first audio-reactive visualizer scaffold.

## Build

Prerequisites:
- Visual Studio 2022 Build Tools (Desktop development with C++)
- CMake 3.26+
- Ninja
- JUCE checked out locally at `D:\dev\JUCE` if you plan to enable JUCE-backed targets later

From a Developer PowerShell for VS 2022:

```powershell
cd D:\dev\visualizer
cmake --preset default
cmake --build --preset debug
```

This builds the desktop app path by default.

The VST3 bridge plugin target is currently disabled by default:

```powershell
cmake --preset default -DVISUALIZER_BUILD_PLUGIN=OFF
```

If your JUCE checkout lives somewhere else, override it during configure:

```powershell
cmake --preset default -DVISUALIZER_JUCE_PATH=E:\path\to\JUCE
```

If using a normal PowerShell session and the compiler is not found, open Developer PowerShell first.
