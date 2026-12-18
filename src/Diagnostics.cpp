#include "Diagnostics.hpp"
#include <Geode/Geode.hpp>
#include <vector>

#ifdef GEODE_IS_WINDOWS
	#ifndef NOMINMAX
		#define NOMINMAX
	#endif
	#include <Windows.h>
	#include <powrprof.h>
#endif

using namespace geode::prelude;

namespace sys {
#ifdef GEODE_IS_WINDOWS
	// Masque des cœurs de plus haute EfficiencyClass (= P-cores) dans le groupe 0
	static DWORD_PTR pCoreMask() {
		DWORD len = 0;
		GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
		if (!len) return 0;
		std::vector<char> buf(len);
		if (!GetLogicalProcessorInformationEx(RelationProcessorCore,
			reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data()), &len)) return 0;
		int mx = 0, mn = 255;
		for (size_t off = 0; off < len;) {
			auto* p = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data() + off);
			mx = std::max<int>(mx, p->Processor.EfficiencyClass);
			mn = std::min<int>(mn, p->Processor.EfficiencyClass);
			off += p->Size;
		}
		if (mx == mn) return 0; // pas hybride
		DWORD_PTR mask = 0;
		for (size_t off = 0; off < len;) {
			auto* p = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data() + off);
			if (p->Processor.EfficiencyClass == mx && p->Processor.GroupMask[0].Group == 0)
				mask |= p->Processor.GroupMask[0].Mask;
			off += p->Size;
		}
		return mask;
	}

	void applyProcess(bool highPriority, bool pinPCores) {
		if (highPriority) {
			// jamais REALTIME_PRIORITY_CLASS (risque de freeze système)
			SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
		}
		if (pinPCores) {
			if (auto mask = pCoreMask()) {
				if (!SetProcessAffinityMask(GetCurrentProcess(), mask))
					log::warn("SetProcessAffinityMask a échoué");
				else log::info("GD épinglé sur les P-cores (masque {:#x})", (unsigned long long)mask);
			}
		}
	}

	static bool sameGuid(GUID const& a, GUID const& b) { return std::memcmp(&a, &b, sizeof(GUID)) == 0; }

	std::string windowsChecks() {
		std::string o = "## Vérifications Windows\n";

		DWORD v = 0, sz = sizeof(v);
		LONG r = RegGetValueA(HKEY_CURRENT_USER, "Software\\Microsoft\\GameBar", "AutoGameModeEnabled",
			RRF_RT_REG_DWORD, nullptr, &v, &sz);
		if (r == ERROR_SUCCESS) o += v ? "- Mode Jeu : activé\n" : "- Mode Jeu : **désactivé** → à activer (Paramètres > Jeux > Mode Jeu)\n";
		else o += "- Mode Jeu : réglage non défini (probablement activé par défaut)\n";

		static const GUID HIGH = {0x8c5e7fda, 0xe8bf, 0x4a96, {0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c}};
		static const GUID BAL  = {0x381b4222, 0xf694, 0x41f0, {0x96, 0x85, 0x9f, 0x0d, 0x1b, 0x7c, 0xb0, 0xb4}};
		static const GUID SAVE = {0xa1841308, 0x3541, 0x4fab, {0xbc, 0x81, 0xf7, 0x15, 0x56, 0xf2, 0x0b, 0x4a}};
		static const GUID ULT  = {0xe9a42b02, 0xd5df, 0x448d, {0xaa, 0x00, 0x03, 0xf1, 0x47, 0x49, 0xeb, 0x61}};
		GUID* g = nullptr;
		if (PowerGetActiveScheme(nullptr, &g) == ERROR_SUCCESS && g) {
			if (sameGuid(*g, HIGH) || sameGuid(*g, ULT)) o += "- Plan d'alimentation : performances élevées / optimales ✔\n";
			else if (sameGuid(*g, BAL)) o += "- Plan d'alimentation : **Équilibré** → passe en Performances élevées ou optimales\n";
			else if (sameGuid(*g, SAVE)) o += "- Plan d'alimentation : **Économie d'énergie** → à changer pour jouer\n";
			else o += "- Plan d'alimentation : personnalisé\n";
			LocalFree(g);
		}

		std::string ov;
		if (GetModuleHandleA("GameOverlayRenderer64.dll")) ov += " Steam";
		if (GetModuleHandleA("DiscordHook64.dll")) ov += " Discord";
		if (GetModuleHandleA("nvspcap64.dll")) ov += " NVIDIA";
		o += ov.empty() ? "- Overlays injectés : aucun détecté (détection partielle)\n"
		                : "- Overlays injectés dans GD :**" + ov + "** → à désactiver\n";
		return o;
	}
#else
	void applyProcess(bool, bool) {}
	std::string windowsChecks() { return ""; }
#endif
}
