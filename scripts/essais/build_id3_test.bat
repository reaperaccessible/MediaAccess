@echo off
REM v2.82 (Jack): build and run the ID3 reader test (guard pages, see id3_test.cpp).
REM   build_id3_test.bat          check + fuzz the new reader (exit 0 = pass)
REM   build_id3_test.bat old      run the pre-2.82 reader on files (a) and (e)
REM Run from anywhere; output in tmp\jack\.
setlocal
set "PROJ=%~dp0..\.."
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 (echo vcvars64 failed & exit /b 2)
pushd "%PROJ%"
if not exist tmp\jack\obj mkdir tmp\jack\obj
cl /nologo /EHsc /utf-8 /O1 /Zi /std:c++17 /DUNICODE /D_UNICODE /Iinclude ^
   scripts\essais\id3_test.cpp scripts\essais\id3_old.cpp src\id3v2.cpp ^
   /Fo:tmp\jack\obj\ /Fd:tmp\jack\obj\ /Fe:tmp\jack\id3_test.exe >tmp\jack\build_id3.log 2>&1
if errorlevel 1 (type tmp\jack\build_id3.log & popd & exit /b 2)
if /i not "%1"=="old" goto newtest
echo --- old reader, file a ---
tmp\jack\id3_test.exe --old tmp\jack\a_v22_pic_first.mp3
echo exit code %errorlevel%
echo --- old reader, file e ---
tmp\jack\id3_test.exe --old tmp\jack\e_v23_corrupt.mp3
echo exit code %errorlevel%
popd
exit /b 0
:newtest
tmp\jack\id3_test.exe tmp\jack
set "RC=%errorlevel%"
popd
exit /b %RC%
