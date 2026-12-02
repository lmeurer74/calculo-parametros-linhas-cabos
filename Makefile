# Makefile para compilação nativa e 100% estática via MSYS2 MinGW-w64 (UCRT64)
CXX      := g++
WINDRES  := windres
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -MMD -MP -Isrc
WX_CXXFLAGS := $(shell wx-config --static --cxxflags 2>/dev/null | sed 's/-DWXUSINGDLL//g')
WX_LIBS     := $(shell wx-config --static --libs adv,core,base 2>/dev/null | sed 's/[^ ]*liblzma\.dll\.a/-Wl,-Bstatic -llzma/g')

BUILD_DIR := build
TARGET_GUI := $(BUILD_DIR)/line_calc_gui.exe

CORE_SRCS := \
	src/ConductorCatalogManager.cpp \
	src/ConductorModel.cpp \
	src/LineGeometry.cpp \
	src/SymmetricalComponents.cpp \
	src/LineParameters.cpp \
	src/ProjectSerializer.cpp \
	src/ReportGenerator.cpp

GUI_SRCS := \
	src/MainFrameBase.cpp \
	src/ConductorPickerDialogBase.cpp \
	src/ConductorPickerDialog.cpp \
	src/GeometryViewerDialog.cpp \
	src/MainFrame.cpp \
	src/AppMain.cpp

CORE_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(CORE_SRCS))
GUI_OBJS  := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(GUI_SRCS))
RES_OBJ   := $(BUILD_DIR)/resources.o

.PHONY: all clean wxui

all: $(TARGET_GUI)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(WX_CXXFLAGS) -c $< -o $@

$(RES_OBJ): src/resources.rc src/app_icon.ico | $(BUILD_DIR)
	$(shell wx-config --static --rescomp 2>/dev/null | sed 's/-DWXUSINGDLL//g') -Isrc -i $< -o $@

$(TARGET_GUI): $(CORE_OBJS) $(GUI_OBJS) $(RES_OBJ)
	$(CXX) -mwindows -static -static-libgcc -static-libstdc++ $(CORE_OBJS) $(GUI_OBJS) $(RES_OBJ) $(WX_LIBS) -o $@

clean:
	rm -rf $(BUILD_DIR)

-include $(CORE_OBJS:.o=.d) $(GUI_OBJS:.o=.d)
