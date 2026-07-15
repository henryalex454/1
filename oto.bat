@echo off
setlocal

set "ROOT=%CD%"
set "OUT=%ROOT%\review_now"

if exist "%OUT%" rmdir /S /Q "%OUT%"
mkdir "%OUT%"

echo Copying critical source files...

if exist "%ROOT%\app\src\main\cpp\mesh\marching_cubes.h" copy "%ROOT%\app\src\main\cpp\mesh\marching_cubes.h" "%OUT%\" >nul
if exist "%ROOT%\app\src\main\cpp\mesh\marching_cubes.cpp" copy "%ROOT%\app\src\main\cpp\mesh\marching_cubes.cpp" "%OUT%\" >nul

if exist "%ROOT%\app\src\main\cpp\volume\tsdf.h" copy "%ROOT%\app\src\main\cpp\volume\tsdf.h" "%OUT%\" >nul
if exist "%ROOT%\app\src\main\cpp\volume\tsdf.cpp" copy "%ROOT%\app\src\main\cpp\volume\tsdf.cpp" "%OUT%\" >nul

if exist "%ROOT%\app\src\main\cpp\core\native_tests.cpp" copy "%ROOT%\app\src\main\cpp\core\native_tests.cpp" "%OUT%\" >nul
if exist "%ROOT%\app\src\main\cpp\CMakeLists.txt" copy "%ROOT%\app\src\main\cpp\CMakeLists.txt" "%OUT%\CMakeLists_cpp.txt" >nul

if exist "%ROOT%\app\src\main\java\com\example\camera\CameraXPipeline.kt" copy "%ROOT%\app\src\main\java\com\example\camera\CameraXPipeline.kt" "%OUT%\" >nul
if exist "%ROOT%\app\src\main\AndroidManifest.xml" copy "%ROOT%\app\src\main\AndroidManifest.xml" "%OUT%\" >nul

if exist "%ROOT%\app\build.gradle.kts" copy "%ROOT%\app\build.gradle.kts" "%OUT%\app_build.gradle.kts.txt" >nul
if exist "%ROOT%\build.gradle.kts" copy "%ROOT%\build.gradle.kts" "%OUT%\root_build.gradle.kts.txt" >nul

echo Writing recursive matched file list...
(
echo ===== matched critical files =====
if exist "%ROOT%\app\src\main\cpp\mesh\marching_cubes.h" echo app\src\main\cpp\mesh\marching_cubes.h
if exist "%ROOT%\app\src\main\cpp\mesh\marching_cubes.cpp" echo app\src\main\cpp\mesh\marching_cubes.cpp
if exist "%ROOT%\app\src\main\cpp\volume\tsdf.h" echo app\src\main\cpp\volume\tsdf.h
if exist "%ROOT%\app\src\main\cpp\volume\tsdf.cpp" echo app\src\main\cpp\volume\tsdf.cpp
if exist "%ROOT%\app\src\main\cpp\core\native_tests.cpp" echo app\src\main\cpp\core\native_tests.cpp
if exist "%ROOT%\app\src\main\cpp\CMakeLists.txt" echo app\src\main\cpp\CMakeLists.txt
if exist "%ROOT%\app\src\main\java\com\example\camera\CameraXPipeline.kt" echo app\src\main\java\com\example\camera\CameraXPipeline.kt
if exist "%ROOT%\app\src\main\AndroidManifest.xml" echo app\src\main\AndroidManifest.xml
if exist "%ROOT%\app\build.gradle.kts" echo app\build.gradle.kts
if exist "%ROOT%\build.gradle.kts" echo build.gradle.kts
) > "%OUT%\matched_files.txt"

echo Done.
echo Review folder created:
echo %OUT%
pause