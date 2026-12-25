@echo off
setlocal
pushd "%~dp0" || exit /b 1
if not exist build mkdir build
set "name=BudsKeeper"
set "shellDelay=/DELAYLOAD:shell32.dll"
set "flag=/DNDEBUG"
if /i "%~1"=="test" (
  set "shellDelay="
  set "name=Fixture"
  set "flag=/DFIXTURE"
)
rc.exe /nologo /fo build\BudsKeeper.res src\BudsKeeper.rc || goto fail
cl.exe /nologo /utf-8 /std:c++17 /EHsc /W4 /O2 /MT %flag% /Fo"build\%name%.obj" /Fe"build\%name%.exe" src\BudsKeeper.cpp build\BudsKeeper.res /link /MANIFEST:EMBED /SUBSYSTEM:WINDOWS /DYNAMICBASE /NXCOMPAT /DEPENDENTLOADFLAG:0x800 %shellDelay% /DELAYLOAD:ole32.dll /DELAYLOAD:version.dll /Brepro || goto fail
popd
exit /b 0
:fail
popd
exit /b 1
