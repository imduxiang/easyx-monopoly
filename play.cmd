@echo off
setlocal
pushd "%~dp0" || exit /b 1
where cmake >nul 2>&1 || (
    echo Install CMake 3.16+ and add it to PATH, then try again.
    goto failed
)
if not defined CMAKE_GENERATOR if not exist build-win\CMakeCache.txt (
    where mingw32-make >nul 2>&1 && where g++ >nul 2>&1 && set "CMAKE_GENERATOR=MinGW Makefiles"
)
cmake -S . -B build-win -DBUILD_EASYX_CLIENT=ON -DFETCH_EASYX=ON -DCMAKE_BUILD_TYPE=Release || goto failed
cmake --build build-win --target monopoly --config Release --parallel || goto failed
start "" "build-win\Release\monopoly.exe" || goto failed
popd
exit /b 0

:failed
popd
pause
exit /b 1
