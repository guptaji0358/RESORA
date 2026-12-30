# Qt location changed (30 December 2026)

Qt under `D:\Library\Qt6` was deleted. Update Qt paths in this project's configurations
(CMake presets and cache, build and run scripts, IDE settings, tests, packaging).

## Replacement available

| Old path | New path |
|---|---|
| `E:\sdktest\Qt6\6.12.0\msvc2022_64` (removed) | `E:\Tools\Frameworks\Qt\6.12.1\msvc2022_64` |
| `D:\Library\Qt6\6.12.0\msvc2022_64` | `E:\Tools\Frameworks\Qt\6.12.1\msvc2022_64` |
| `D:\Apps\Qt6\6.12.0\msvc2022_64` (older location) | `E:\Tools\Frameworks\Qt\6.12.1\msvc2022_64` |
| `C:\Qt\6.12.0\msvc2022_64` (older location) | `E:\Tools\Frameworks\Qt\6.12.1\msvc2022_64` |

`E:` is a removable drive and must be plugged in. After switching, delete the old CMake build folder and reconfigure.

## No replacement yet

- A MinGW build: `E:\Tools\Frameworks\Qt\6.12.1\mingw_64` exists, but no matching MinGW compiler has been checked. The project uses MSVC.
- MinGW compilers (`Tools\mingw1310_64`, `Tools\mingw1510_64`).
- Qt's `CMake_64`, `Ninja` and Qt Creator under `D:\Library\Qt6\Tools`.

Do **not** put the MSVC path into a MinGW configuration: the two are not compatible. If this
project needs a MinGW kit or those tools, check whether they have been reinstalled; if not,
tell the user and ask where they are instead of guessing a path.
