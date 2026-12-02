cmake_minimum_required(VERSION 3.16)
project(CalculoZCondutores VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Fontes do núcleo numérico desacoplado da interface gráfica
set(CORE_SOURCES
    src/ConductorCatalogManager.cpp
    src/ConductorModel.cpp
    src/LineGeometry.cpp
    src/SymmetricalComponents.cpp
    src/LineParameters.cpp
    src/ProjectSerializer.cpp
    src/ReportGenerator.cpp
)

add_library(line_calc_core STATIC ${CORE_SOURCES})
target_include_directories(line_calc_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Executável de testes automatizados (compilado caso a pasta tests/ exista localmente)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ValidationTests.cpp")
    add_executable(line_calc_tests tests/ValidationTests.cpp)
    target_link_libraries(line_calc_tests PRIVATE line_calc_core)
    if(MINGW)
        target_link_options(line_calc_tests PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

# Localiza wxWidgets 3.2 preferencialmente em modo estático
set(wxWidgets_USE_STATIC ON)
find_package(wxWidgets 3.2 COMPONENTS adv core base REQUIRED)
include(${wxWidgets_USE_FILE})

set(GUI_SOURCES
    src/MainFrameBase.cpp
    src/ConductorPickerDialogBase.cpp
    src/ConductorPickerDialog.cpp
    src/GeometryViewerDialog.cpp
    src/MainFrame.cpp
    src/AppMain.cpp
)

if(WIN32)
    list(APPEND GUI_SOURCES src/resources.rc)
endif()

add_executable(line_calc_gui WIN32 ${GUI_SOURCES})
target_include_directories(line_calc_gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(line_calc_gui PRIVATE line_calc_core ${wxWidgets_LIBRARIES})

# Remove definição de DLL caso presente no cache e aplica linkagem estática no MinGW
get_target_property(EXISTING_DEFS line_calc_gui COMPILE_DEFINITIONS)
if(EXISTING_DEFS)
    list(REMOVE_ITEM EXISTING_DEFS "WXUSINGDLL")
    set_target_properties(line_calc_gui PROPERTIES COMPILE_DEFINITIONS "${EXISTING_DEFS}")
endif()
target_compile_options(line_calc_gui PRIVATE -UwxUSINGDLL -UWXUSINGDLL)

if(MINGW)
    target_link_options(line_calc_gui PRIVATE -static -static-libgcc -static-libstdc++)
endif()
