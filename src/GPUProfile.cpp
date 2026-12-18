#include "GPUProfile.hpp"
#include <Geode/Geode.hpp>
#include <Geode/cocos/platform/CCGL.h>
#include <algorithm>
#include <cctype>
#include <cstring>

namespace gpu {
	static const Model MODELS[] = {
		{"HD Graphics 2500", 6},  {"HD Graphics 3000", 12}, {"HD Graphics 4000", 16},
		{"HD Graphics 4200", 20}, {"HD Graphics 4400", 20}, {"HD Graphics 4600", 20},
		{"HD Graphics 5500", 24}, {"HD Graphics 520", 24},  {"HD Graphics 530", 24},
		{"HD Graphics 620", 24},  {"HD Graphics 630", 24},
		{"UHD Graphics 600", 18}, {"UHD Graphics 605", 18}, {"UHD Graphics 610", 12},
		{"UHD Graphics 620", 24}, {"UHD Graphics 630", 24}, {"UHD Graphics 730", 24},
		{"UHD Graphics 770", 32},
		{"Iris Pro Graphics 5200", 40}, {"Iris Plus Graphics 640", 48},
		{"Iris Plus Graphics 655", 48}, {"Iris Plus Graphics G7", 64},
		{"Iris Xe Graphics", 96},
		{"Arc A380", 128}, {"Arc A750", 448},
	};

	// minuscules, sans (R)/(TM), précédé d'un espace (pour les limites de mots)
	static std::string norm(std::string s) {
		std::string o = " ";
		for (char c : s) o += (char)std::tolower((unsigned char)c);
		for (auto t : {"(r)", "(tm)"}) {
			size_t p;
			while ((p = o.find(t)) != std::string::npos) o.erase(p, std::strlen(t));
		}
		return o;
	}

	std::string detectRenderer() {
		auto r = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
		return r ? r : "";
	}

	bool isIntel() {
		auto v = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
		auto r = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
		std::string all = norm(std::string(v ? v : "") + " " + (r ? r : ""));
		return all.find("intel") != std::string::npos;
	}

	const Model* findModel(std::string const& renderer) {
		auto n = norm(renderer);
		for (auto const& m : MODELS) {
			if (n.find(norm(m.name)) != std::string::npos) return &m;
		}
		return nullptr;
	}

	const Model* findByName(std::string const& name) {
		for (auto const& m : MODELS) {
			if (name == m.name) return &m;
		}
		return nullptr;
	}

	Profile profileFor(int c) {
		if (c <= 16) return {Tier::UltraLow, 0.25f, true, 60};
		if (c <= 24) return {Tier::Low, 0.50f, true, 60};
		if (c <= 48) return {Tier::Medium, 0.75f, true, 60};
		return {Tier::High, 1.0f, false, 0};
	}

	const char* tierName(Tier t) {
		switch (t) {
			case Tier::UltraLow: return "Ultra-bas";
			case Tier::Low: return "Bas";
			case Tier::Medium: return "Moyen";
			default: return "Élevé";
		}
	}
}
