@echo off
rem Compile the game with the "possible loss of data" warning switched back on (the project silences it),
rem so the compiler lists every place where a profile number still flows into a narrower type.
rem The result is a report, not a usable executable. See Vengeance/VRProfileID.h.
rem
rem Builds the game and the map editor, because the editor compiles code the game does not.
rem usage: profileid_analysis.cmd <log folder>
rem then:  python profileid_report.py <log folder>\build.log
setlocal
set "SRC=%~dp0..\.."
set "LOGDIR=%~1"
if "%LOGDIR%"=="" (echo usage: profileid_analysis.cmd ^<log folder^> & exit /b 1)
if not exist "%LOGDIR%" mkdir "%LOGDIR%"

call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64_x86 > nul 2>&1
if errorlevel 1 (echo vcvarsall failed & exit /b 1)
rem 'ninja' on PATH can be a Python shim that CMake cannot execute; use the one shipped with Visual Studio.
set "NINJA=C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe"

cd /d "%SRC%" || exit /b 1
cmake --preset msvc-relwithdebinfo -B "%SRC%\build\vr-profileid-analysis" "-DApplications=JA2;JA2MAPEDITOR" -DJA2_TESTS=OFF "-DCMAKE_MAKE_PROGRAM=%NINJA%" "-DCMAKE_RUNTIME_OUTPUT_DIRECTORY=%SRC%/build/vr-profileid-analysis/bin" > "%LOGDIR%\configure.log" 2>&1
if errorlevel 1 (echo configure failed & exit /b 2)

rem _CL_ is appended to every compiler command line, so it overrides the project's /wd4244 and /WX.
rem --clean-first: these flags come from the environment, which the build system cannot see change.
set "CL=/wd4127"
set "_CL_=/w14244 /w14242 /WX- /diagnostics:column"
cmake --build "%SRC%\build\vr-profileid-analysis" --clean-first -- -k 0 -j 16 > "%LOGDIR%\build.log" 2>&1
echo build finished with exit code %errorlevel% (warnings are expected; see the report)
exit /b 0
