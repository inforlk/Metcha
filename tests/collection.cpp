// Validate registration and construction from all three distinct translation units.
#include "../src/plugin.hpp"
#include <cassert>
#include <cstdio>
#include <memory>
#include <set>

void init(Plugin* p);

int main() {
    Plugin plugin;
    init(&plugin);
    assert(pluginInstance == &plugin);
    const std::set<std::string> expected = {"Gemina", "Quaterna", "Bina"};
    std::set<std::string> actual;
    for (auto* model : plugin.models) {
        assert(model->plugin == &plugin);
        assert(actual.insert(model->slug).second);
        std::unique_ptr<Module> module(model->createModule());
        assert(module && module->model == model);
        if (model->slug == "Gemina") {
            assert(module->params.size() == 29 && module->inputs.size() == 12 && module->outputs.size() == 4);
        } else if (model->slug == "Quaterna") {
            assert(module->params.size() == 28 && module->inputs.size() == 28 && module->outputs.size() == 10);
        } else if (model->slug == "Bina") {
            assert(module->params.size() == 14 && module->inputs.size() == 16 && module->outputs.size() == 6);
        }
    }
    assert(actual == expected);
    std::puts("PASS: one Metcha plugin registers all three models with distinct controls and ports");
}
