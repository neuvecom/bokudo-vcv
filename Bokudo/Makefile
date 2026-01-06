# VCV Rack SDK path - relative to this Makefile
RACK_DIR ?= ../Rack-SDK

# Flags
FLAGS +=
CFLAGS +=
CXXFLAGS +=

# Linker flags
LDFLAGS +=

# Source files
SOURCES += src/plugin.cpp
SOURCES += src/BokudoCanvas.cpp

# Distributables
DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += $(wildcard presets)

# Include VCV Rack plugin makefile
include $(RACK_DIR)/plugin.mk
