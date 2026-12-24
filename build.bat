@echo off
rem (Two lines: a bare "exit /b" in one block with the command returned 0 when the build or a test failed.)
if not defined RT3_BUILD_LOCKED python "%~dp0tools\runlock.py" --build %*
if not defined RT3_BUILD_LOCKED exit /b %ERRORLEVEL%
rem Builds (32-bit, the game is a 32-bit exe; needs Visual Studio 2019 C++ build tools):
rem   out\rt3re.dll       the reimplementation, loaded into RT3.exe
rem   out\rt3re_test.dll  same code + differential tests (replaces WinMain with the test runner)
rem   out\rt3re.exe       launcher: starts RT3.exe and loads rt3re.dll into it
rem   out\OpenRT3.exe     standalone: runs the game in its own process with rt3re.dll
rem and copies them into the game folder. "build.bat test" also runs the tests.
setlocal
set VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars32.bat
if not exist "%VCVARS%" (echo vcvars32.bat not found, edit VCVARS in build.bat & exit /b 1)
call "%VCVARS%" >nul 2>nul
cd /d "%~dp0"
set GAME=..\Railroad Tycoon 3 Full Game
if not exist out\obj mkdir out\obj
if not exist out\objt mkdir out\objt
rem The game's read-only data, copied from RT3.exe for src\core\rdata.cpp (not in the repository).
python tools\gen_rdata.py || exit /b 1
rem The name and version the build shows (log, the exe's properties).
python tools\gen_version.py || exit /b 1
rc /nologo /fo out\openrt3.res out\gen\openrt3.rc || exit /b 1
set CFLAGS=/nologo /O2 /MT /W3 /EHsc /std:c++17 /Zi /Isrc /Iout\gen /D_CRT_SECURE_NO_WARNINGS /MP /arch:IA32 /fp:precise
rem A program names its .pdb by the file alone, not by the folder it was built in (a debugger looks beside the program).
set PDBALT=/PDBALTPATH:%%_PDB%%
rem D3DX 8 (src\core\d3dx8.h): rt3re.dll calls the copy in the game image. With
rem RT3_LINK_D3DX=1 it links an SDK's d3dx8.lib instead (RT3_DX81SDK, else next to this
rem repository). The DirectX 8.1 SDK (October 2001) is not the exe's build: its SSE math
rem differs (simcheck draws different vertices), so this stays off until a byte-identical
rem d3dx8.lib (probably 8.1b) is found. The test DLL always uses the image's copy.
if not defined RT3_DX81SDK set RT3_DX81SDK=%~dp0..\reversing_notes\tools\dx81sdk-main
set D3DX_DEF=
set D3DX_LIB=
if "%RT3_LINK_D3DX%"=="1" if exist "%RT3_DX81SDK%\lib\d3dx8.lib" (
    set D3DX_DEF=/DRT3_D3DX8_LINKED
    rem (d3dx8.lib names VC6's iostream library libci.lib, which it does not use; its
    rem _snprintf / sscanf are the old CRT's, its CPU detection reads the registry)
    set D3DX_LIB="%RT3_DX81SDK%\lib\d3dx8.lib" /NODEFAULTLIB:libci.lib legacy_stdio_definitions.lib advapi32.lib
)
set LIB_SRC=src\developer_menu.cpp src\hook\*.cpp src\core\*.cpp src\engine\*.cpp src\game\*.cpp src\assets\*.cpp
cl %CFLAGS% %D3DX_DEF% /LD src\dllmain.cpp src\harness.cpp src\drawtrace.cpp %LIB_SRC% /Foout\obj\ /Fdout\rt3re.pdb /Fe:out\rt3re.dll /link %PDBALT% /MAP:out\rt3re.map user32.lib gdi32.lib ole32.lib version.lib %D3DX_LIB% || exit /b 1
cl %CFLAGS% /DRT3_DIFFTESTS /LD tests\*.cpp %LIB_SRC% /Foout\objt\ /Fdout\rt3re_test.pdb /Fe:out\rt3re_test.dll /link %PDBALT% /MAP:out\rt3re_test.map user32.lib version.lib || exit /b 1
cl %CFLAGS% src\launcher\launcher.cpp /Foout\obj\ /Fe:out\rt3re.exe /link %PDBALT% || exit /b 1
rem Standalone: loads RT3.exe's image at 0x400000 itself (see openrt3.cpp).
cl %CFLAGS% src\launcher\openrt3.cpp out\openrt3.res /Foout\obj\ /Fe:out\OpenRT3.exe /link %PDBALT% /BASE:0x10000 /FIXED /DYNAMICBASE:NO /SAFESEH:NO /SUBSYSTEM:WINDOWS user32.lib || exit /b 1
copy /y out\OpenRT3.exe "%GAME%" >nul
copy /y out\rt3re.dll "%GAME%" >nul
copy /y out\rt3re_test.dll "%GAME%" >nul
copy /y out\rt3re.exe "%GAME%" >nul
copy /y src\launcher\LaunchDeveloperMenu.bat "%GAME%" >nul
echo built and installed rt3re.dll rt3re_test.dll rt3re.exe OpenRT3.exe
if /i not "%1"=="test" exit /b 0
python tools\checkconv.py || exit /b 1
rem The tests run in the unmodded game: a mirror without mods (tools\stockgame.py).
set STOCK=
for /f "delims=" %%m in ('python tools\stockgame.py') do set STOCK=%%m
if not defined STOCK exit /b 1
pushd "%STOCK%"
"%CD%\rt3re.exe" --test %2
set RC=%ERRORLEVEL%
rem The leaf functions' test runs in a process of its own (see tests\difftest.cpp).
if "%2"=="" (
    rem (without coverage probes: tools\coverage.py counts the leaf table itself)
    set RT3RE_COVERAGE=
    "%CD%\rt3re.exe" --test --filter=leaves_all --log=difftest_leaves.log
    if errorlevel 1 set /a RC=RC+1
    findstr /c:"leaf functions tested" /c:"passed," difftest_leaves.log
)
popd
exit /b %RC%
