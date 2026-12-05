# Host-runnable unit tests for the pure uxcd modules + the compose import.
# No OpenWrt libraries needed (no ubus/uloop): only the C++ standard library
# and the vendored JSON sources. `make test` at the repo root delegates here.
CXX?=g++
CXXFLAGS?=--std=c++20 -Wall -Wextra -Werror \
	-Wno-error=ignored-qualifiers -Wno-error=deprecated-copy \
	-Wno-error=missing-field-initializers
# The -Wno-error=* carve-outs are for pre-existing quirks of the vendored
# json headers (const-qualified returns, deprecated-copy, designated-init):
# upstream builds with plain -Wall. Our own code stays -Werror clean.
# The vendored json SOURCES build with plain -Wall like upstream (they trip
# -Wextra/-Werror); only our own objects get the strict flags.
JSON_CXXFLAGS?=--std=c++20 -Wall

ROOT:=..
BUILD:=build
INCS:=-I$(ROOT)/include -I$(ROOT)/ubus_cpp/json/include

JSON_SRCS:=$(wildcard $(ROOT)/ubus_cpp/json/src/*.cpp)
MOD_SRCS:=$(ROOT)/src/uxcd_fs.cpp $(ROOT)/src/uxcd_cron.cpp \
	$(ROOT)/src/uxcd_validate.cpp $(ROOT)/src/uxcd_units.cpp

JSON_OBJS:=$(patsubst $(ROOT)/ubus_cpp/json/src/%.cpp,$(BUILD)/json_%.o,$(JSON_SRCS))
MOD_OBJS:=$(patsubst $(ROOT)/src/%.cpp,$(BUILD)/%.o,$(MOD_SRCS))
COMPOSE_OBJ:=$(BUILD)/compose.o

TESTS:=test_cron test_validate test_units test_fs test_compose
BINS:=$(addprefix $(BUILD)/,$(TESTS))

all: run

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/json_%.o: $(ROOT)/ubus_cpp/json/src/%.cpp | $(BUILD)
	$(CXX) $(JSON_CXXFLAGS) $(INCS) -c -o $@ $<

$(BUILD)/uxcd_%.o: $(ROOT)/src/uxcd_%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCS) -c -o $@ $<

$(COMPOSE_OBJ): $(ROOT)/src/compose.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCS) -c -o $@ $<

$(BUILD)/test_%: test_%.cpp $(MOD_OBJS) $(COMPOSE_OBJ) $(JSON_OBJS) test_helpers.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCS) -o $@ test_$*.cpp $(MOD_OBJS) $(COMPOSE_OBJ) $(JSON_OBJS)

run: $(BINS)
	set -e; for t in $(BINS); do ./$$t; done
	sh check_version.sh

fuzz: | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCS) -o $(BUILD)/fuzz_compose fuzz_compose.cpp $(COMPOSE_OBJ) $(JSON_OBJS)
	./$(BUILD)/fuzz_compose

clean:
	rm -rf $(BUILD)

.PHONY: all run fuzz clean
