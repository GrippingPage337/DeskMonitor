# Builds the firmware's drawing and data code on a Linux PC, to run tests and
# render widget previews as PNG files. Not needed to flash the board.
#
#   make test       run the host tests
#   make preview    write PNGs to docs/previews/
#
# LIBS must point at a folder holding LovyanGFX and ArduinoJson, e.g. the Arduino
# IDE's libraries folder:  make LIBS=~/Arduino/libraries preview

LIBS ?= $(HOME)/Arduino/libraries
FW   := ../../firmware/DeskMonitor
LGFX := $(LIBS)/LovyanGFX/src
BUILD := build

CXX ?= g++
CC  ?= gcc
FLAGS := -O2 -DLGFX_LINUX_FB -DLGFX_USE_V1 -I$(FW) -I$(LGFX) -I$(LIBS)/ArduinoJson/src -I.
CXXFLAGS := -std=gnu++17 $(FLAGS) -Wall -Wno-unused-parameter
CFLAGS := $(FLAGS)

LGFX_SRC := $(LGFX)/lgfx/v1/LGFXBase.cpp $(LGFX)/lgfx/v1/lgfx_fonts.cpp \
            $(LGFX)/lgfx/v1/lgfx_v1.cpp $(LGFX)/lgfx/v1/lgfx_v1_panel.cpp \
            $(LGFX)/lgfx/v1/lgfx_v1_platforms.cpp $(LGFX)/lgfx/v1/lgfx_v1_touch.cpp
LGFX_C   := $(wildcard $(LGFX)/lgfx/utility/*.c) $(wildcard $(LGFX)/lgfx/Fonts/*/*.c)

# Firmware sources that don't touch Arduino or ESP-IDF APIs.
FW_PURE := timeutil.cpp model.cpp printer_proto.cpp
FW_UI   := palette.cpp ui.cpp art.cpp strips.cpp carousel.cpp \
           w_today.cpp w_week.cpp w_weather.cpp w_drive.cpp w_print.cpp extras.cpp

PURE_OBJ := $(addprefix $(BUILD)/fw_,$(FW_PURE:.cpp=.o))
UI_OBJ   := $(addprefix $(BUILD)/fw_,$(FW_UI:.cpp=.o))
LGFX_OBJ := $(addprefix $(BUILD)/lgfx_,$(notdir $(LGFX_SRC:.cpp=.o))) \
            $(addprefix $(BUILD)/lgfxc_,$(notdir $(LGFX_C:.c=.o)))

.PHONY: test sections preview sim clean
test: $(BUILD)/tests
	./$(BUILD)/tests fixtures/payload.json

sections: $(BUILD)/check_sections
	./$(BUILD)/check_sections

$(BUILD)/check_sections: check_sections.cpp $(PURE_OBJ) $(UI_OBJ) $(LGFX_OBJ) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lpthread

preview: $(BUILD)/preview
	./$(BUILD)/preview fixtures/payload.json ../../docs/previews

# Frames for the web simulator (tools/sim). Written to build/frames, then packed.
sim: $(BUILD)/simframes
	./$(BUILD)/simframes fixtures/payload.json $(BUILD)/frames
	python3 ../sim/pack.py $(BUILD)/frames ../sim/out && cp ../sim/index.html ../sim/out/

$(BUILD)/simframes: simframes.cpp host.h $(PURE_OBJ) $(UI_OBJ) $(LGFX_OBJ) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ simframes.cpp $(PURE_OBJ) $(UI_OBJ) $(LGFX_OBJ) -lpthread

$(BUILD)/tests: tests.cpp host.h $(PURE_OBJ) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ tests.cpp $(PURE_OBJ)

$(BUILD)/preview: preview.cpp host.h $(PURE_OBJ) $(UI_OBJ) $(LGFX_OBJ) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ preview.cpp $(PURE_OBJ) $(UI_OBJ) $(LGFX_OBJ) -lpthread

$(BUILD)/fw_%.o: $(FW)/%.cpp $(wildcard $(FW)/*.h) | $(BUILD)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD)/lgfx_%.o: $(LGFX)/lgfx/v1/%.cpp | $(BUILD)
	$(CXX) $(FLAGS) -std=gnu++17 -w -c -o $@ $<

$(BUILD)/lgfxc_%.o: | $(BUILD)
	$(CC) $(CFLAGS) -w -c -o $@ $(filter %/$*.c,$(LGFX_C))

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
