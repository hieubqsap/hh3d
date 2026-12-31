# Nintendo Switch SDK build (devkitPro/libnx).
ifeq ($(strip $(DEVKITPRO)),)
$(error DEVKITPRO is not set. Install devkitPro or use the Docker command in README)
endif
.DEFAULT_GOAL := all
TOPDIR ?= $(CURDIR)
include $(DEVKITPRO)/libnx/switch_rules

PLAYER ?= 0
TARGET := HH3D-NX
BUILD := build-player$(PLAYER)
SOURCES := source
INCLUDES := include
APP_TITLE := HH3D NX
APP_AUTHOR := HH3D NX Project
APP_VERSION := 0.1.0
NO_ICON := 1
ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CXXFLAGS := -g -O2 -Wall -Wextra -std=gnu++17 -ffunction-sections -fdata-sections $(ARCH) $(INCLUDE) -D__SWITCH__
LDFLAGS = -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,--gc-sections -Wl,-Map,$(notdir $*.map)
LIBDIRS := $(PORTLIBS) $(LIBNX)
PKG_CONFIG ?= $(DEVKITPRO)/portlibs/switch/bin/aarch64-none-elf-pkg-config
PKGS := libcurl
ifeq ($(PLAYER),1)
PKGS := mpv libcurl
CXXFLAGS += -DHH_ENABLE_MPV
endif
ifneq ($(MAKECMDGOALS),clean)
ifeq ($(shell $(PKG_CONFIG) --exists $(PKGS) && echo yes),)
$(error Missing portlib pkg-config packages: $(PKGS). See README)
endif
endif
CXXFLAGS += $(shell $(PKG_CONFIG) --cflags $(PKGS) 2>/dev/null)
LIBS := $(shell $(PKG_CONFIG) --static --libs $(PKGS) 2>/dev/null) -lnx

ifneq ($(BUILD),$(notdir $(CURDIR)))
export OUTPUT := $(CURDIR)/$(TARGET)
export TOPDIR := $(CURDIR)
export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
export LD := $(CXX)
export OFILES := $(CPPFILES:.cpp=.o)
export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) $(foreach dir,$(LIBDIRS),-I$(dir)/include) -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)
export NROFLAGS := --nacp=$(OUTPUT).nacp
.PHONY: all clean $(BUILD)
all: $(BUILD)
$(BUILD):
	@mkdir -p $@
	@rm -f $(OUTPUT).elf $(OUTPUT).nro
	@$(MAKE) --no-print-directory -C $@ -f $(TOPDIR)/Makefile PLAYER=$(PLAYER)
clean:
	rm -rf build-player0 build-player1 $(TARGET).nro $(TARGET).elf $(TARGET).nacp
else
.PHONY: all
all: $(OUTPUT).nro
$(OUTPUT).nro: $(OUTPUT).elf $(OUTPUT).nacp
$(OUTPUT).elf: $(OFILES)
-include $(DEPSDIR)/*.d
endif
