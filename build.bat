@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "SDK=external\reshade"
set "REV=18deaa52de0c425a78b329e9cb3c497281cd00ec"
if not exist "%SDK%\.git" (
    git clone --no-checkout --filter=blob:none https://github.com/crosire/reshade.git "%SDK%" || exit /b 1
)
git -C "%SDK%" checkout --detach "%REV%" || exit /b 1
git -C "%SDK%" submodule update --init --depth 1 -- deps/imgui || exit /b 1
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_ADDON=ON || exit /b 1
cmake --build build --config Release --parallel || exit /b 1
ctest --test-dir build -C Release --output-on-failure || exit /b 1
cmake --install build --config Release --prefix build/package || exit /b 1
echo Build complete in build\package
