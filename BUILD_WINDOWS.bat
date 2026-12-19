@echo off
setlocal
if "%QT_DIR%"=="" (
  echo Set QT_DIR to your Qt MSVC installation, for example:
  echo set QT_DIR=C:\Qt\6.8.0\msvc2022_64
  exit /b 1
)
cmake -S . -B build -DCMAKE_PREFIX_PATH="%QT_DIR%"
if errorlevel 1 exit /b 1
cmake --build build --config Release
if errorlevel 1 exit /b 1
"%QT_DIR%\bin\windeployqt.exe" build\Release\MorphCube.exe
if errorlevel 1 exit /b 1
echo Build completed. See build\Release\MorphCube.exe
