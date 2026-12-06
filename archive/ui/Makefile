CXX = g++
CXXFLAGS = -O2 -Wall -std=c++17
CPPFLAGS = -I. -Iinclude -I../imgui -I../imgui/backends $(shell sdl2-config --cflags)
LDFLAGS =
LDLIBS = $(shell sdl2-config --libs) -lGL

IMGUI_SOURCES = \
	../imgui/imgui.cpp \
	../imgui/imgui_draw.cpp \
	../imgui/imgui_tables.cpp \
	../imgui/imgui_widgets.cpp \
	../imgui/backends/imgui_impl_sdl2.cpp \
	../imgui/backends/imgui_impl_opengl3.cpp

UI_SOURCES = \
	welcome/nebula_ui.cpp \
	welcome/host_demo.cpp \
	welcome/nebula_system.cpp \
	welcome/nebula_system_backend.cpp \
	apps/terminal/terminal.cpp \
	apps/file_manager/file_manager.cpp \
	apps/settings/settings.cpp \
	apps/system_monitor/system_monitor.cpp \
	apps/text_editor/text_editor.cpp \
	apps/calculator/calculator.cpp \
	apps/image_viewer/image_viewer.cpp \
	apps/color_picker/color_picker.cpp \
	apps/color_picker/theme_store.cpp \
	apps/search/search.cpp \
	apps/storage_manager/storage_manager.cpp \
	apps/app_center/app_center.cpp

OBJS = $(IMGUI_SOURCES:.cpp=.o) $(UI_SOURCES:.cpp=.o)
TARGET = nebula_ui_demo

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -o $@ $(OBJS) $(LDFLAGS) $(LDLIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: all clean
