# Chiev Launcher: hosts, mods, the Store and saves for GTA VI PC builds. It carries no mod menu: Install takes the
# Chiev VI menu from github.com/Lechefdev/chiev-vi's latest release (see EnsureMenu in src/launcher.inc).
cmake_minimum_required(VERSION 3.24)
project(chiev_launcher LANGUAGES CXX RC)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CHIEV_VERSION "1.0.5" CACHE STRING "Chiev Launcher version")

string(REPLACE "." ";" parts "${CHIEV_VERSION}")
list(LENGTH parts n)
while(n LESS 4)
  list(APPEND parts 0)
  math(EXPR n "${n} + 1")
endwhile()
string(REPLACE ";" "," CHIEV_VERSION_RC "${parts}")
configure_file(src/payload_ids.h.in ${CMAKE_CURRENT_BINARY_DIR}/payload_ids.h @ONLY)
set(assets ${CMAKE_CURRENT_SOURCE_DIR}/assets)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/launcher.rc
"#include \"payload_ids.h\"
#include <winres.h>
IDR_LOGO RCDATA \"${assets}/chiev-logo.png\"
IDR_TRANSLATIONS RCDATA \"${CMAKE_CURRENT_SOURCE_DIR}/lang/translations.txt\"
IDI_CHIEV ICON \"${assets}/chiev.ico\"
VS_VERSION_INFO VERSIONINFO
FILEVERSION CHIEV_VERSION_RC
PRODUCTVERSION CHIEV_VERSION_RC
FILEOS VOS_NT_WINDOWS32
FILETYPE VFT_APP
BEGIN
  BLOCK \"StringFileInfo\"
  BEGIN
    BLOCK \"040904b0\"
    BEGIN
      VALUE \"CompanyName\", \"Chiev (open source, github.com/Lechefdev/chiev-launcher)\"
      VALUE \"FileDescription\", \"Chiev Launcher\"
      VALUE \"FileVersion\", \"${CHIEV_VERSION}\"
      VALUE \"ProductName\", \"Chiev Launcher\"
      VALUE \"ProductVersion\", \"${CHIEV_VERSION}\"
      VALUE \"LegalCopyright\", \"GPL-3.0-or-later\"
      VALUE \"OriginalFilename\", \"Chiev-Launcher.exe\"
    END
  END
  BLOCK \"VarFileInfo\"
  BEGIN
    VALUE \"Translation\", 0x409, 1200
  END
END
")
set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/launcher.rc PROPERTIES OBJECT_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lang/translations.txt)
add_executable(chiev_launcher WIN32 src/setup.cpp ${CMAKE_CURRENT_BINARY_DIR}/launcher.rc src/setup.manifest)
set_target_properties(chiev_launcher PROPERTIES OUTPUT_NAME Chiev-Launcher)
target_include_directories(chiev_launcher PRIVATE ${CMAKE_CURRENT_BINARY_DIR} src)
target_compile_definitions(chiev_launcher PRIVATE UNICODE _UNICODE)
target_compile_options(chiev_launcher PRIVATE /W4 /utf-8)
target_link_libraries(chiev_launcher PRIVATE comctl32 shell32 ole32 advapi32 winhttp bcrypt uxtheme dwmapi gdiplus shlwapi)
