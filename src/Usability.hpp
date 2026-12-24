#pragma once
#include <string>
#include <cctype>
#include <algorithm>

namespace gemina {

static constexpr int THEME_COUNT = 3, THEME_SCHEMA = 2;
static const char* const THEME_NAMES[] = {"Pure", "Mono", "Grid"};
static const unsigned THEME_LED_RGB[] = {0xe9f0fa, 0xffac44, 0x62e6d5};
static const unsigned THEME_LCD_RGB[] = {0xe9f0fa, 0xffe1aa, 0x62e6d5};

inline int clampTheme(int t) {
	return std::max(0, std::min(THEME_COUNT - 1, t));
}

// Legacy Orange/Stealth -> Pure, Cream -> Mono, Electric Blue -> Grid.
inline int migrateTheme(int t) {
	return t == 2 ? 1 : t == 3 ? 2 : 0;
}
inline int readTheme(int t, int schema) {
	return schema == THEME_SCHEMA ? clampTheme(t) : migrateTheme(t);
}
inline unsigned lcdRgb(int theme) {
	return THEME_LCD_RGB[clampTheme(theme)];
}

static const int LEGACY_PRESETS = 128, LEGACY_FACTORY = 64;
static const int FACTORY_PRESETS = 256, PRESET_SLOTS = 384, EXPANDED_FACTORY = 192;
inline bool isFactorySlot(int slot) {
	return (slot >= 0 && slot < LEGACY_FACTORY) ||
		(slot >= LEGACY_PRESETS && slot < LEGACY_PRESETS + EXPANDED_FACTORY);
}
inline int factorySlot(int number) {
	return number < LEGACY_FACTORY ? number : LEGACY_PRESETS + number - LEGACY_FACTORY;
}

static const char* const THEME_FILES[] = {
	"res/MetchaGemina.svg", "res/Mono.svg", "res/Grid.svg"
};
static const char* const CATEGORIES[] = {
	"Unsorted / User", "Bass", "Lead", "Pad",
	"Ambient", "Percussion", "FX", "Experimental"
};
static const char* const JOIN_LABELS[] = {
	"Solo - OSC 1 only", "Ring - multiply", "Min - lower signal", "Pong - opposite halves",
	"Interleave - weave", "AND - bitwise", "XOR - bitwise", "Glitch - bits",
	"ADD - mix", "SUB - difference", "MAX - higher signal", "OR - bitwise",
	"NAND - inverted AND", "MORPH - Macro blend", "FOLD - folding", "PHASE - phase modulation"
};
static const char* const JOIN_SHORT[] = {
	"Solo", "Ring", "Min", "Pong",
	"Interleave", "AND", "XOR", "Glitch",
	"ADD", "SUB", "MAX", "OR",
	"NAND", "MORPH", "FOLD", "PHASE"
};
inline std::string lowerText(std::string s) {
	for (auto& c : s) {
		c = char(std::tolower(static_cast<unsigned char>(c)));
	}
	return s;
}
inline bool matchesSearch(const std::string& value, const std::string& query) {
	return lowerText(value).find(lowerText(query)) != std::string::npos;
}
inline int factoryCategory(int i) {
	static const int tags[64] = {
		0, 2, 5, 1, 7, 3, 3, 5, 2, 7, 6, 2, 6, 7, 2, 6,
		2, 3, 6, 3, 2, 4, 2, 2, 1, 4, 7, 2, 5, 2, 1, 7,
		7, 2, 4, 3, 2, 5, 7, 4, 4, 5, 2, 2, 1, 4, 6, 6,
		4, 3, 2, 2, 1, 4, 6, 7, 5, 7, 1, 4, 7, 3, 4, 4
	};
	return i >= 0 && i < 64 ? tags[i] : 0;
}
}
