# Metcha: Gemina, Quaterna, Bina, Plexa.
# Si no defines RACK_DIR, se busca el Rack SDK en ../Rack-SDK
RACK_DIR ?= ../Rack-SDK

SOURCES += $(wildcard src/*.cpp src/quaterna/*.cpp src/bina/*.cpp src/plexa/*.cpp)

DISTRIBUTABLES += $(wildcard res/*.svg) $(wildcard res/components/*.svg)
DISTRIBUTABLES += $(wildcard res/Quaterna/*.svg res/Quaterna/components/*.svg res/Bina/*.svg res/Bina/components/*.svg res/Plexa/*.svg res/Plexa/components/*.svg)
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += $(wildcard docs/*) README.md CHANGELOG.md
DISTRIBUTABLES += patches

ifneq ($(filter-out demo test,$(or $(MAKECMDGOALS),all)),)
include $(RACK_DIR)/plugin.mk
endif

.PHONY: test
test:
	python3 tests/demo_patch.py
	mkdir -p build
	$(CXX) -std=c++11 -O2 -D_GLIBCXX_ASSERTIONS tests/regression.cpp -o build/regression -lm
	./build/regression
	$(CXX) -std=c++11 -O2 -D_GLIBCXX_ASSERTIONS tests/quality.cpp -o build/quality -lm
	./build/quality
	$(CXX) -std=c++11 -O2 -D_GLIBCXX_ASSERTIONS tests/echo.cpp -o build/echo -lm
	./build/echo
	$(CXX) -std=c++11 -O2 -D_GLIBCXX_ASSERTIONS tests/optimization.cpp -o build/optimization -pthread -lm
	./build/optimization
	python3 tests/quaterna/demo_patch.py
	python3 tests/bina/demo_patch.py
	$(CXX) -std=c++11 -O2 -Wall -Wextra -D_GLIBCXX_ASSERTIONS -fsanitize=address,undefined -no-pie tests/quaterna/engine.cpp -o build/quaterna_engine
	./build/quaterna_engine
	$(CXX) -std=c++11 -O2 -Wall -Wextra -D_GLIBCXX_ASSERTIONS -fsanitize=address,undefined -no-pie tests/bina/engine.cpp -o build/bina_engine
	./build/bina_engine
	$(CXX) -std=c++11 -O2 -Wall -Wextra -Wno-unused-variable -fsanitize=address,undefined -no-pie tests/fx204.cpp -o build/fx204
	./build/fx204
	python3 tests/plexa/demo_patch.py
	$(CXX) -std=c++11 -O2 -Wall -Wextra -D_GLIBCXX_ASSERTIONS -fsanitize=address,undefined -no-pie tests/plexa/engine.cpp -o build/plexa_engine
	./build/plexa_engine

# Ejemplos de audio (WAV) y medida de CPU del motor sin abrir Rack: make demo
demo: tests/render.cpp tests/quaterna/render.cpp tests/bina/render.cpp tests/plexa/render.cpp
	mkdir -p build demos/Gemina demos/Quaterna demos/Bina demos/Plexa
	$(CXX) -std=c++11 -O2 tests/render.cpp -o build/render_gemina -lm
	$(CXX) -std=c++11 -O2 tests/quaterna/render.cpp -o build/render_quaterna -lm
	$(CXX) -std=c++11 -O2 tests/bina/render.cpp -o build/render_bina -lm
	./build/render_gemina demos/Gemina
	./build/render_quaterna demos/Quaterna
	./build/render_bina demos/Bina
	$(CXX) -std=c++11 -O2 tests/plexa/render.cpp -o build/render_plexa -lm
	./build/render_plexa demos/Plexa
.PHONY: demo

# Linux, con el Rack SDK. Compila el módulo directamente en el ejecutable.
.PHONY: test-rack
test-rack:
	mkdir -p build
	$(CXX) -std=c++11 -O1 -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/rack_smoke.cpp -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack -o build/rack_smoke
	./build/rack_smoke
	$(CXX) -std=c++11 -O1 -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/extended.cpp -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack -o build/extended
	./build/extended
	$(CXX) -std=c++11 -O1 -Werror=misleading-indentation -Werror=switch -isystem $(RACK_DIR)/include -isystem $(RACK_DIR)/dep/include tests/usability.cpp -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack -o build/usability
	./build/usability
	$(CXX) -std=c++11 -O2 -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/factory_presets.cpp -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack -o build/factory_presets
	./build/factory_presets
	$(CXX) -std=c++11 -O2 -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/quaterna/module.cpp -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack -o build/quaterna_module
	./build/quaterna_module
	$(CXX) -std=c++11 -O2 -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/bina/module.cpp -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack -o build/bina_module
	./build/bina_module
	$(CXX) -std=c++11 -O2 -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/plexa/module.cpp -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack $(LDLIBS) -o build/plexa_module
	./build/plexa_module
	$(CXX) -std=c++11 -O1 -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/collection.cpp $(SOURCES) -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack -o build/collection
	./build/collection

.PHONY: test-step
test-step:
	mkdir -p build
	$(CXX) -std=c++11 -O2 -pthread -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/step_menu.cpp -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack -o build/step_menu
	./build/step_menu

.PHONY: bench-plexa
bench-plexa:
	mkdir -p build
	$(CXX) -std=c++11 -O3 -march=nehalem -funsafe-math-optimizations -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/plexa/bench.cpp -L$(RACK_DIR) -Wl,-rpath,$(abspath $(RACK_DIR)) -lRack $(LDLIBS) -o build/plexa_bench
	./build/plexa_bench
