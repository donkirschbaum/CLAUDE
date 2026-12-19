# Needs DPF next to the sources: git clone --recursive https://github.com/DISTRHO/DPF.git
NAME = Kolben
FILES_DSP = src/KolbenPlugin.cpp
FILES_UI  = src/KolbenUI.cpp
DPF_PATH ?= DPF
DPF_BUILD_DIR ?= $(CURDIR)/build
DPF_TARGET_DIR ?= $(CURDIR)/bin
include $(DPF_PATH)/Makefile.plugins.mk
BUILD_CXX_FLAGS += -Isrc
TARGETS ?= vst3 clap
all: dgl $(TARGETS)
dgl:
	$(MAKE) -C $(DPF_PATH)/dgl opengl
.PHONY: dgl
