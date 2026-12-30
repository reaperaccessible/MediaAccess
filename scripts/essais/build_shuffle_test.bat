@echo off
REM v2.83: build and run the shuffle module tests (exit 0 = pass). Output in tmp\shuffle\.
setlocal
set "PROJ=%~dp0..\.."
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 (echo vcvars64 failed & exit /b 2)
pushd "%PROJ%"
if not exist tmp\shuffle\obj mkdir tmp\shuffle\obj
cl /nologo /EHsc /utf-8 /O2 /W4 /std:c++17 /DUNICODE /D_UNICODE /DNOMINMAX /Iinclude ^
   scripts\essais\shuffle_test.cpp src\shuffle.cpp ^
   /Fo:tmp\shuffle\obj\ /Fe:tmp\shuffle\shuffle_test.exe >tmp\shuffle\build.log 2>&1
if errorlevel 1 (type tmp\shuffle\build.log & popd & exit /b 2)
findstr /c:"warning" tmp\shuffle\build.log
tmp\shuffle\shuffle_test.exe
set "RC=%errorlevel%"
popd
exit /b %RC%
