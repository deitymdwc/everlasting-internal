@echo off
cd /d "D:\Andromeda-Dota2-Base-master\ImGuiPreview"
call "D:\Programms\buildtools\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul 2>&1

set ANDROMEDA=D:\Andromeda-Dota2-Base-master\Andromeda-Dota2-Base\Andromeda
set IMGUI_DIR=%ANDROMEDA%\Common\Include\ImGui
set IMGUI_PARENT=%ANDROMEDA%\Common\Include
set FREETYPE_DIR=%IMGUI_PARENT%
set IMGUI_FREETYPE=%IMGUI_DIR%\Misc\freetype
set OUT=D:\Andromeda-Dota2-Base-master\ImGuiPreview\ImGuiPreview.exe
set FREETYPE_LIB=D:\Andromeda-Dota2-Base-master\Andromeda-Dota2-Base\freetype.lib

cl /nologo /O2 /MT /EHsc /std:c++17 ^
    /I"%IMGUI_PARENT%" /I"%IMGUI_DIR%" /I"%FREETYPE_DIR%" ^
    /DWIN32 /D_WINDOWS /DNDEBUG /DNOMINMAX /DIMGUI_ENABLE_FREETYPE ^
    main.cpp ^
    gui\menu.cpp ^
    gui\group.cpp ^
    gui\form.cpp ^
    "%IMGUI_DIR%\imgui.cpp" ^
    "%IMGUI_DIR%\imgui_draw.cpp" ^
    "%IMGUI_DIR%\imgui_tables.cpp" ^
    "%IMGUI_DIR%\imgui_widgets.cpp" ^
    "%IMGUI_DIR%\imgui_impl_win32.cpp" ^
    "%IMGUI_DIR%\imgui_impl_dx11.cpp" ^
    "%IMGUI_FREETYPE%\imgui_freetype.cpp" ^
    /Fe"%OUT%" ^
    /link d3d11.lib "%FREETYPE_LIB%" user32.lib gdi32.lib

if %errorlevel% equ 0 (
    echo Build OK: %OUT%
) else (
    echo Build FAILED
)
