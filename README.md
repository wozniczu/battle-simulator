# Battle Simulator

C++17, SFML 3, CMake 3.22+. Point CMake at the SFML SDK (`include`, `lib`, `bin`), e.g. with `-DCMAKE_PREFIX_PATH=...`, or unpack it into `third_party/SFML-3.0.0-msvc-x64` / `...-x86` (as in `CMakeLists.txt`).

```text
cmake -S . -B build
cmake --build build
```

Run `projekt.exe` from the **repository root** (next to the `fonts/` and `textures/` folders).
