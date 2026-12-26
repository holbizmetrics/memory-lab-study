@echo off
setlocal
cd /d "%~dp0.." || exit /b 1
if not exist outputs mkdir outputs
call "C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /fp:precise native\unison-study.cpp /Fooutputs\unison-study.obj /Feoutputs\unison-study.exe 1>&2
if errorlevel 1 exit /b 1
outputs\unison-study.exe %*
exit /b %errorlevel%
