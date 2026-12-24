#pragma once
#include "plugin.hpp"
#include "Usability.hpp"
#include <atomic>

// Defaults for newly added modules only. Existing patches retain their own choice.
inline std::atomic<int>& geminaDefaultTheme() {
	static std::atomic<int> value{0};
	return value;
}
inline void loadGeminaPreferences() {
	auto* root = json_load_file(asset::user("MetchaGemina-settings.json").c_str(), 0, nullptr);
	if (root) {
		auto* value = json_object_get(root, "defaultTheme");
		if (json_is_integer(value)) geminaDefaultTheme() = gemina::readTheme(int(json_integer_value(value)), int(json_integer_value(json_object_get(root, "themeSchema"))));
		json_decref(root);
	}
}
inline bool saveGeminaPreferences(int theme) {
	theme = gemina::clampTheme(theme);
	auto* root = json_object();
	json_object_set_new(root, "defaultTheme", json_integer(theme));
	json_object_set_new(root, "themeSchema", json_integer(gemina::THEME_SCHEMA));
	int result = json_dump_file(root, asset::user("MetchaGemina-settings.json").c_str(), JSON_INDENT(2));
	json_decref(root);
	if (result != 0) return false;
	geminaDefaultTheme() = theme;
	return true;
}
