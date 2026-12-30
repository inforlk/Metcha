// Curvas guardadas por el usuario y tema por defecto, comunes a todos los módulos Plexa.
#pragma once
#include "../plugin.hpp"
#include "Shape.hpp"

namespace plexa {

inline json_t* shapeToJson(const Shape& s) {
	json_t* list = json_array();
	for (const auto& q : s.p) json_array_append_new(list, json_pack("[f,f,f,i]", (double) q.x, (double) q.y, (double) q.mid, q.type));
	return list;
}
inline bool shapeFromJson(json_t* list, Shape& s) {
	if (!json_is_array(list) || json_array_size(list) < 2) return false;
	std::vector<Point> p;
	size_t i;
	json_t* q;
	json_array_foreach(list, i, q) {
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

	static std::string path() { return asset::user("MetchaPlexa.json"); }
	Library() {
		json_t* root = json_load_file(path().c_str(), 0, nullptr);
		if (!root) {
			// No se pisa un archivo que existe y no se entiende.
			if (system::isFile(path())) system::rename(path(), path() + ".bak");
			return;
		}
		defaultTheme = clamp((int) json_integer_value(json_object_get(root, "defaultTheme")), 0, 2);
		size_t i;
		json_t* e;
		json_array_foreach(json_object_get(root, "shapes"), i, e) {
			const char* name = json_string_value(json_object_get(e, "name"));
			Shape s;
			if (name && shapeFromJson(json_object_get(e, "points"), s)) entries.push_back({name, s});
		}
		json_decref(root);
	}
	bool write() const {
		json_t* root = json_object();
		json_object_set_new(root, "defaultTheme", json_integer(defaultTheme));
		json_t* list = json_array();
		for (const auto& e : entries) {
			json_t* j = json_object();
			json_object_set_new(j, "name", json_string(e.name.c_str()));
			json_object_set_new(j, "points", shapeToJson(e.shape));
			json_array_append_new(list, j);
		}
		json_object_set_new(root, "shapes", list);
		std::string temp = path() + ".tmp";
		bool ok = json_dump_file(root, temp.c_str(), JSON_INDENT(1) | JSON_REAL_PRECISION(7)) == 0;
		json_decref(root);
		if (ok) {
			system::remove(path());
			ok = system::rename(temp, path());
		}
		if (!ok) WARN("Plexa: could not write %s", path().c_str());
		return ok;
	}
	bool save(const std::string& name, const Shape& s) {
		for (auto& e : entries) if (e.name == name) {
			e.shape = s;
			return write();
		}
		entries.push_back({name, s});
		return write();
	}
	bool erase(const std::string& name) {
		for (size_t i = 0; i < entries.size(); i++) if (entries[i].name == name) {
			entries.erase(entries.begin() + i);
			return write();
		}
		return false;
	}
};
// Solo se usa desde el hilo de la interfaz.
inline Library& library() {
	static Library l;
	return l;
}

} // namespace plexa
