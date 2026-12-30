// Curvas guardadas por el usuario y tema por defecto, comunes a todos los Quaterna.
#pragma once
#include "plugin.hpp"
#include "Shape.hpp"

namespace quaterna {

inline json_t* shapeToJson(const Shape& s) {
	json_t* list = json_array();
	for (const auto& q : s.p) json_array_append_new(list, json_pack("[f,f,f,i]", (double) q.x, (double) q.y, (double) q.mid, q.type));
	return list;
}
inline bool shapeFromJson(json_t* list, Shape& s) {
	if (!json_is_array(list) || json_array_size(list) < 2 || json_array_size(list) > MAX_POINTS) return false;
	std::vector<Point> p;
	size_t i;
	json_t* q;
	json_array_foreach(list, i, q) {
		if (!json_is_array(q) || json_array_size(q) != 4 ||
			!json_is_number(json_array_get(q, 0)) || !json_is_number(json_array_get(q, 1)) ||
			!json_is_number(json_array_get(q, 2)) || !json_is_integer(json_array_get(q, 3))) return false;
		p.push_back(Point(json_number_value(json_array_get(q, 0)), json_number_value(json_array_get(q, 1)),
			json_number_value(json_array_get(q, 2)), json_integer_value(json_array_get(q, 3))));
	}
	s = Shape(p);
	return true;
}

struct Library {
	struct Entry { std::string name; Shape shape; };
	std::vector<Entry> entries;
	int defaultTheme = 0;

	static std::string path() { return asset::user("MetchaCurves.json"); }
	static const char* themeKey() { return "themeQuaterna"; }
	void readShapes(json_t* root, const std::string& suffix = "") {
		size_t i;
		json_t* e;
		json_array_foreach(json_object_get(root, "shapes"), i, e) {
			const char* name = json_string_value(json_object_get(e, "name"));
			Shape s;
			if (!name || !shapeFromJson(json_object_get(e, "points"), s)) continue;
			std::string unique = name;
			auto exists = [&](const std::string& n) {
				for (const auto& entry : entries) if (entry.name == n) return true;
				return false;
			};
			if (exists(unique)) {
				unique += suffix.empty() ? " (copy)" : suffix;
				const std::string base = unique;
				for (int n = 2; exists(unique); ++n) unique = base + " " + std::to_string(n);
			}
			entries.push_back({unique, s});
		}
	}
	Library() { refresh(); }
	void refresh() {
		entries.clear();
		json_t* root = json_load_file(path().c_str(), 0, nullptr);
		if (!json_is_object(root)) {
			if (root) json_decref(root);
			root = json_load_file((path() + ".bak").c_str(), 0, nullptr);
		}
		if (json_is_object(root)) {
			defaultTheme = clamp((int) json_integer_value(json_object_get(root, themeKey())), 0, 2);
			readShapes(root);
			json_decref(root);
			return;
		}
		if (root) json_decref(root);
		// Read both legacy stores without modifying or removing them.
		for (const char* module : {"Quaterna", "Bina"}) {
			std::string source = asset::user(std::string("Metcha") + module + ".json");
			json_t* old = json_load_file(source.c_str(), 0, nullptr);
			if (!json_is_object(old)) {
				if (old) json_decref(old);
				old = json_load_file((source + ".bak").c_str(), 0, nullptr);
			}
			if (json_is_object(old)) {
				readShapes(old, std::string(" (") + module + ")");
				if (std::string(themeKey()) == std::string("theme") + module)
					defaultTheme = clamp((int) json_integer_value(json_object_get(old, "defaultTheme")), 0, 2);
			}
			if (old) json_decref(old);
		}
	}
	bool write() const {
		json_t* root = json_object();
		json_t* previous = json_load_file(path().c_str(), 0, nullptr);
		for (const char* key : {"themeQuaterna", "themeBina"}) {
			int value = int(json_integer_value(json_object_get(previous, key)));
			if (!json_is_object(previous)) {
				std::string oldPath = asset::user(std::string("Metcha") + (key[4] == 'Q' ? "Quaterna" : "Bina") + ".json");
				json_t* old = json_load_file(oldPath.c_str(), 0, nullptr);
				value = int(json_integer_value(json_object_get(old, "defaultTheme")));
				if (old) json_decref(old);
			}
			json_object_set_new(root, key, json_integer(std::string(key) == themeKey() ? defaultTheme : clamp(value, 0, 2)));
		}
		if (previous) json_decref(previous);
		json_t* list = json_array();
		for (const auto& e : entries) {
			json_t* j = json_object();
			json_object_set_new(j, "name", json_string(e.name.c_str()));
			json_object_set_new(j, "points", shapeToJson(e.shape));
			json_array_append_new(list, j);
		}
		json_object_set_new(root, "shapes", list);
		const std::string target = path(), backup = target + ".bak", temp = target + ".tmp";
		bool ok = json_dump_file(root, temp.c_str(), JSON_INDENT(1) | JSON_REAL_PRECISION(7)) == 0;
		json_decref(root);
		if (ok) {
			// POSIX can replace atomically. Windows may require moving the old file first.
			if (!system::rename(temp, target)) {
				bool moved = false;
				if (system::isFile(target)) {
					// Keep the last readable copy until the new file is safely installed.
					json_t* old = json_load_file(target.c_str(), 0, nullptr);
					bool valid = json_is_object(old);
					if (old) json_decref(old);
					if (valid) {
						if (system::isFile(backup)) system::remove(backup);
						moved = system::rename(target, backup);
					}
					else {
						// Never overwrite the recovery copy with a damaged primary.
						moved = system::rename(target, target + ".corrupt");
					}
					ok = moved;
				}
				if (ok) ok = system::rename(temp, target);
				if (!ok && moved && !system::isFile(target) && system::isFile(backup))
					system::rename(backup, target);
			}
		}
		if (!ok) WARN("Quaterna: could not write %s", path().c_str());
		return ok;
	}
	bool save(const std::string& name, const Shape& s) {
		refresh();
		for (auto& e : entries) if (e.name == name) {
			Shape previous = e.shape;
			e.shape = s;
			if (write()) return true;
			e.shape = std::move(previous);
			return false;
		}
		entries.push_back({name, s});
		if (write()) return true;
		entries.pop_back();
		return false;
	}
	bool erase(const std::string& name) {
		refresh();
		for (size_t i = 0; i < entries.size(); i++) if (entries[i].name == name) {
			Entry previous = entries[i];
			entries.erase(entries.begin() + i);
			if (write()) return true;
			entries.insert(entries.begin() + i, std::move(previous));
			return false;
		}
		return false;
	}
};
// Solo se usa desde el hilo de la interfaz.
inline Library& library() {
	static Library l;
	return l;
}

} // namespace quaterna
