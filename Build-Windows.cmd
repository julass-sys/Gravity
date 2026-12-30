@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul || goto missing
cmake -S . -B build-win -G "Visual Studio 17 2022" -A x64 || goto fail
cmake --build build-win --config Release --target GravityTests Gravity_VST3 --parallel 4 || goto fail
ctest --test-dir build-win -C Release --output-on-failure || goto fail
echo Gotowe. Skopiuj caly folder Gravity.vst3 do C:\Program Files\Common Files\VST3
echo Plik znajduje sie w build-win\Gravity_artefacts\Release\VST3
start "" "build-win\Gravity_artefacts\Release\VST3"
pause
exit /b 0
:missing
echo Wymagany CMake 3.22 lub nowszy w PATH.
:fail
echo Kompilacja przerwana. Sprawdz instalacje Visual Studio 2022 z C++ i Windows SDK.
pause
exit /b 1
