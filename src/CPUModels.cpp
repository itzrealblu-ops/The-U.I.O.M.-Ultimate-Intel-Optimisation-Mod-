#include "CPUModels.hpp"
#include <Geode/Geode.hpp>
#include <algorithm>
#include <cctype>
#include <cstring>

#ifdef GEODE_IS_WINDOWS
	#ifndef NOMINMAX
		#define NOMINMAX
	#endif
	#include <Windows.h>
	#include <intrin.h>
#endif
#ifdef GEODE_IS_MACOS
	#include <sys/sysctl.h>
#endif

namespace cpu {
	static const std::vector<Model> TABLE = {
#include "CPUModels.inc"
	};

	std::vector<Model> const& models() { return TABLE; }

	const Model* findByName(std::string const& name) {
		for (auto const& m : TABLE) if (name == m.name) return &m;
		return nullptr;
	}

	static std::string trim(std::string s) {
		while (!s.empty() && (s.back() == ' ' || s.back() == '\0')) s.pop_back();
		size_t i = 0;
		while (i < s.size() && s[i] == ' ') i++;
		return s.substr(i);
	}

	std::string brand() {
#ifdef GEODE_IS_WINDOWS
		int r[4];
		char b[49] = {0};
		__cpuid(r, 0x80000000);
		if ((unsigned)r[0] < 0x80000004u) return "";
		for (int i = 0; i < 3; i++) {
			__cpuid(r, 0x80000002 + i);
			std::memcpy(b + 16 * i, r, 16);
		}
		return trim(b);
#elif defined(GEODE_IS_MACOS)
		char b[256] = {0};
		size_t sz = sizeof(b);
		if (sysctlbyname("machdep.cpu.brand_string", b, &sz, nullptr, 0) != 0) return "";
		return trim(b);
#else
		return "";
#endif
	}

	std::string vendor() {
#ifdef GEODE_IS_WINDOWS
		int r[4];
		char v[13] = {0};
		__cpuid(r, 0);
		std::memcpy(v, &r[1], 4);
		std::memcpy(v + 4, &r[3], 4);
		std::memcpy(v + 8, &r[2], 4);
		return v;
#elif defined(GEODE_IS_MACOS)
		char v[64] = {0};
		size_t sz = sizeof(v);
		if (sysctlbyname("machdep.cpu.vendor", v, &sz, nullptr, 0) != 0) return "";
		return v;
#else
		return "";
#endif
	}

	static std::string lower(std::string s) {
		for (auto& c : s) c = (char)std::tolower((unsigned char)c);
		return s;
	}

	bool isIntel() {
		if (vendor() == "GenuineIntel") return true;
		return lower(brand()).find("intel") != std::string::npos;
	}

	bool isHybrid() {
#ifdef GEODE_IS_WINDOWS
		DWORD len = 0;
		GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
		if (!len) return false;
		std::vector<char> buf(len);
		if (!GetLogicalProcessorInformationEx(RelationProcessorCore,
			reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data()), &len)) return false;
		int mn = 255, mx = 0;
		for (size_t off = 0; off < len;) {
			auto* p = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data() + off);
			mn = std::min<int>(mn, p->Processor.EfficiencyClass);
			mx = std::max<int>(mx, p->Processor.EfficiencyClass);
			off += p->Size;
		}
		return mx > mn;
#else
		return false;
#endif
	}

	// ---------- détection de la famille à partir du nom commercial ----------
	static const Model* byName(const char* n) { return findByName(n); }

	static const Model* byGen(int g) {
		for (auto const& m : TABLE) if (m.gen == g) return &m;
		return nullptr;
	}

	static bool has(std::string const& s, const char* t) { return s.find(t) != std::string::npos; }

	// extrait le premier nombre (>= minDigits chiffres) après la position pos
	static std::string numberAfter(std::string const& s, size_t pos, size_t minDigits) {
		size_t i = pos;
		while (i < s.size()) {
			if (std::isdigit((unsigned char)s[i])) {
				size_t e = i;
				while (e < s.size() && std::isdigit((unsigned char)s[e])) e++;
				if (e - i >= minDigits) return s.substr(i, e - i);
				i = e;
			} else i++;
		}
		return "";
	}

	static int parseCoreIGen(std::string const& b) {
		for (std::string p : {"i3-", "i5-", "i7-", "i9-", "i3 cpu ", "i5 cpu ", "i7 cpu ", "i9 cpu ", "i3 m ", "i5 m ", "i7 m "}) {
			auto pos = b.find(p);
			if (pos == std::string::npos) continue;
			pos += p.size();
			if (pos < b.size() && b[pos] == 'n') return -1; // i3-N300 etc.
			size_t e = pos;
			while (e < b.size() && std::isdigit((unsigned char)b[e])) e++;
			std::string d = b.substr(pos, e - pos);
			if (d.size() == 5) return std::stoi(d.substr(0, 2));
			if (d.size() == 4) return d[0] == '1' ? std::stoi(d.substr(0, 2)) : d[0] - '0';
			if (d.size() == 3) return 1;
		}
		return 0;
	}

	const Model* detect(std::string const& brandStr) {
		std::string b = lower(brandStr);
		if (b.empty()) return nullptr;

		if (has(b, "xeon")) {
			if (has(b, "xeon(r) w") || has(b, " w-") || has(b, " w3-") || has(b, " w5-") || has(b, " w7-") || has(b, " w9-"))
				return byName(has(b, " w3") || has(b, " w5") || has(b, " w7") || has(b, " w9")
					? "Xeon w3 / w5 / w7 / w9 (Sapphire Rapids-WS)" : "Xeon W (W-1200 à W-3300)");
			if (has(b, "phi")) return byName("Xeon Phi");
			if (has(b, "xeon(r) 6") || has(b, "xeon 6")) return byName("Xeon 6 (Sierra Forest / Granite Rapids / Clearwater Forest)");
			if (has(b, "bronze") || has(b, "silver") || has(b, "gold") || has(b, "platinum"))
				return byName("Xeon Scalable (Bronze / Silver / Gold / Platinum)");
			if (has(b, " d-")) return byName("Xeon D");
			if (has(b, " e3-") || has(b, " e5-") || has(b, " e7-")) return byName("Xeon E3 / E5 / E7");
			return byName("Xeon classiques (Prestonia à Dunnington)");
		}
		if (has(b, "itanium")) return byName("Itanium 2");

		if (has(b, "core(tm) ultra") || has(b, "core ultra")) {
			auto pos = b.find("ultra");
			auto d = numberAfter(b, pos + 5, 3);
			if (!d.empty() && d[0] == '3') return byName("Core Ultra Série 3 (Panther Lake / Nova Lake)");
			if (!d.empty() && d[0] == '2') return byName("Core Ultra Série 2 (Lunar Lake / Arrow Lake)");
			return byName("Core Ultra Série 1 (Meteor Lake)");
		}
		if (has(b, "core(tm)2") || has(b, "core(tm) 2 ")) {
			if (has(b, "quad")) return byName("Core 2 Quad");
			if (has(b, "extreme")) return byName("Core 2 Extreme");
			if (has(b, "solo")) return byName("Core 2 Solo");
			return byName("Core 2 Duo");
		}
		if (has(b, "core(tm) duo")) return byName("Core Duo");
		if (has(b, "core(tm) solo")) return byName("Core Solo");

		if (has(b, "extreme") && (has(b, "i7") || has(b, "i9"))) return byName("Core i7/i9 Extreme Edition (HEDT)");
		int g = parseCoreIGen(b);
		if (g == -1) return byName("Core i3-N300 / N305");
		if (g > 0) { if (auto m = byGen(g)) return m; }

		// Core 3/5/7 (sans "i" ni "Ultra") : Série 1 (1xx) / Série 2 (2xx)
		auto cpos = b.find("core(tm) ");
		if (cpos != std::string::npos) {
			size_t p = cpos + 9;
			if (p + 1 < b.size() && (b[p] == '3' || b[p] == '5' || b[p] == '7') && b[p + 1] == ' ') {
				auto d = numberAfter(b, p + 2, 3);
				if (!d.empty() && d[0] == '2') return byName("Core Série 2 (Raptor Lake / Bartlett Lake)");
				return byName("Core Série 1 (Raptor Lake-U Refresh : Core 3/5/7)");
			}
		}

		if (has(b, "processor n") || has(b, "processor u")) return byName("Intel Processor (N50, N95, N97, N100, N200, U300)");
		if (has(b, "atom")) return byName("Atom (Bonnell à Skymont)");
		if (has(b, "celeron")) {
			auto p = b.find("celeron(r) cpu ");
			if (p != std::string::npos) {
				char c = p + 15 < b.size() ? b[p + 15] : ' ';
				if (std::strchr("gnjuyh", c)) return byName("Celeron moderne (séries G, N, J, U, Y, H)");
			}
			return byName("Celeron classique (2006 et avant)");
		}
		if (has(b, "pentium")) {
			if (has(b, "gold") || has(b, "silver")) return byName("Pentium Gold / Silver");
			if (has(b, "dual-core") || has(b, "dual core")) return byName("Pentium Dual-Core");
			if (has(b, "pentium(r) 4")) return byName(has(b, "extreme") ? "Pentium 4 Extreme Edition" : "Pentium 4");
			if (has(b, "pentium(r) d")) return byName("Pentium D");
			if (has(b, "pentium(r) m")) return byName("Pentium M");
			if (has(b, "pentium(r) iii")) return byName("Pentium III");
			if (has(b, "pentium(r) ii")) return byName("Pentium II");
			if (has(b, "pentium(r) pro")) return byName("Pentium Pro");
			auto p = b.find("pentium(r) cpu ");
			if (p != std::string::npos && p + 15 < b.size() && std::strchr("gnj", b[p + 15])) return byName("Pentium Gold / Silver");
			return byName("Pentium (P5 / P54C / P55C MMX)");
		}
		return nullptr;
	}

	Profile profileFor(Cls c) {
		switch (c) {
			case Cls::Legacy:   return {true, 120};
			case Cls::CoreOld:  return {true, 240};
			case Cls::LowPower: return {true, 240};
			default:            return {false, 360};
		}
	}

	const char* clsName(Cls c) {
		switch (c) {
			case Cls::Legacy: return "Historique";
			case Cls::CoreOld: return "Core ancien (1re-5e gén.)";
			case Cls::CoreMid: return "Core moyen (6e-11e gén.)";
			case Cls::CoreHybrid: return "Hybride P/E-cores";
			case Cls::LowPower: return "Entrée de gamme / basse conso";
			case Cls::Workstation: return "Station de travail";
			default: return "Serveur";
		}
	}
}
