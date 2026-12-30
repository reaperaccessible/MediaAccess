@echo off
REM v2.82 (Jack): build tmp\jack\audio_sessions.exe (see audio_sessions.cpp).
setlocal
set "PROJ=%~dp0..\.."
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 (echo vcvars64 failed & exit /b 2)
pushd "%PROJ%"
if not exist tmp\jack\obj mkdir tmp\jack\obj
cl /nologo /EHsc /O1 /DUNICODE /D_UNICODE scripts\essais\audio_sessions.cpp ^
   /Fo:tmp\jack\obj\ /Fe:tmp\jack\audio_sessions.exe ole32.lib
set "RC=%errorlevel%"
popd
exit /b %RC%
