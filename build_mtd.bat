@echo off
setlocal EnableDelayedExpansion
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d %~dp0
if exist obj rmdir /s /q obj
mkdir obj
if not exist bin\Debug mkdir bin\Debug

set FLAGS=/nologo /EHsc /std:c++20 /utf-8 /MTd /c /ISrc\Main /ISrc\Core /ISrc\Input /ISrc\Animation /ISrc\Collision /ISrc\Scene /ISrc\Gameplay /D_DEBUG /D_WINDOWS /DNOMINMAX

set FAIL=0
for %%F in (
Main\main.cpp Main\application.cpp
Core\direct3d.cpp Core\shader.cpp Core\sprite.cpp Core\textureManager.cpp Core\WICTextureLoader11.cpp
Input\keyboard.cpp Input\input_keyboard.cpp Input\mouse.cpp Input\input_mouse.cpp
Animation\animationFlip.cpp Collision\collision.cpp Collision\DEBUG.cpp
Scene\scene.cpp Scene\title.cpp Scene\pause.cpp Scene\game.cpp
Gameplay\player.cpp Gameplay\bullet.cpp Gameplay\enemy.cpp Gameplay\explosion.cpp
) do (
  echo COMPILE %%F
  cl %FLAGS% /Foobj\%%~nF.obj Src\%%F
  if !ERRORLEVEL! NEQ 0 (
    echo RETRY %%F code=!ERRORLEVEL!
    cl %FLAGS% /Foobj\%%~nF.obj Src\%%F
    if !ERRORLEVEL! NEQ 0 (
      echo FAIL %%F code=!ERRORLEVEL!
      set FAIL=1
    )
  )
  if not exist obj\%%~nF.obj (
    echo MISSING obj %%~nF.obj
    set FAIL=1
  )
)

if !FAIL! NEQ 0 (
  echo COMPILE_INCOMPLETE
  dir /b obj
  exit /b 1
)

echo LINKING 20 objs...
link /nologo /DEBUG /SUBSYSTEM:WINDOWS /MACHINE:X64 /OUT:bin\Debug\Sample.exe obj\*.obj d3d11.lib dxguid.lib windowscodecs.lib user32.lib gdi32.lib ole32.lib
echo LINK_EXIT=!ERRORLEVEL!
if exist bin\Debug\Sample.exe (
  echo BUILD_OK
  dir bin\Debug\Sample.exe
  exit /b 0
)
exit /b 1

