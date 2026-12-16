# Plugin independiente Metcha Gemina.
# Si no defines RACK_DIR, se busca el Rack SDK en ../Rack-SDK
RACK_DIR ?= ../Rack-SDK

SOURCES += $(wildcard src/*.cpp)

DISTRIBUTABLES += $(wildcard res/*.svg) $(wildcard res/components/*.svg)
DISTRIBUTABLES += $(wildcard LICENSE*)

include $(RACK_DIR)/plugin.mk

# Ejemplos de audio (WAV) y medida de CPU del motor sin abrir Rack: make demo
demo: tests/render.cpp src/GeminaEngine.hpp src/GeminaTables.hpp
	$(CXX) -std=c++11 -O2 tests/render.cpp -o tests/render -lm
	mkdir -p demos
	./tests/render demos
.PHONY: demo
