@echo off
setlocal
cd /d "%~dp0.." || exit /b 1
if not exist outputs mkdir outputs
call "C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
for %%T in (spectral-review quality-probe) do (
 cl /nologo /std:c++17 /O2 /EHsc /fp:precise native\%%T.cpp /Fooutputs\%%T.obj /Feoutputs\%%T.exe
 if errorlevel 1 exit /b 1
)
py -3 native\check-quality.py
exit /b %errorlevel%
