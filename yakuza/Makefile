# The Yakuza package's reader, on its own. No file of the port in this chain: par.cpp includes nothing but the
# standard library, and the sound side nothing but its own third_party/.
#
#     make test              the block tests, which need no file
#     make check PAR=<path>  the block tests, then a real fv2.par
#     make dump_cri          the sound bank's reader (build/bin/dump_cri <fv2.acb> [fv2.awb])
#     make sound ACB=<path> AWB=<path>   that reader, run on a real bank
#
# The paths are fv2-recomp's -- src/machine, tools/machine -- so that not one line of the sources changes
# between the two repositories.
CXX ?= g++
CC ?= gcc
CXXFLAGS ?= -std=c++20 -O2 -g -Wall -Wno-unused-function
CFLAGS ?= -O2 -g -w
OBJ ?= build/obj
BIN ?= build/bin

PAR ?=
ACB ?=
AWB ?=

all: test

$(OBJ)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -Isrc/machine -MMD -MP -c $< -o $@

$(OBJ)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BIN)/test_par: $(OBJ)/src/machine/par.o $(OBJ)/tools/machine/test_par.o
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ -o $@

CRI_OBJ = $(OBJ)/src/sound/cri.o $(OBJ)/src/sound/hca.o $(OBJ)/src/sound/fv2_cri.o \
          $(OBJ)/third_party/clhca/clhca.o $(OBJ)/third_party/criutf/cri_utf.o

$(BIN)/dump_cri: $(CRI_OBJ) $(OBJ)/tools/sound/dump_cri.o
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ -o $@ -lm

$(BIN)/play_midi: $(CRI_OBJ) $(OBJ)/tools/sound/play_midi.o
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ -o $@ -lm

dump_cri: $(BIN)/dump_cri $(BIN)/play_midi

test: $(BIN)/test_par
	$(BIN)/test_par

check: $(BIN)/test_par
	@test -n "$(PAR)" || (echo "make check PAR=<path to fv2.par>"; exit 1)
	$(BIN)/test_par "$(PAR)"

sound: $(BIN)/dump_cri
	@test -n "$(ACB)" || (echo "make sound ACB=<path to fv2.acb> [AWB=<path to fv2.awb>]"; exit 1)
	$(BIN)/dump_cri "$(ACB)" $(if $(AWB),"$(AWB)",)

clean:
	rm -rf build

.PHONY: all test check clean dump_cri sound
-include $(shell find $(OBJ) -name '*.d' 2>/dev/null)
