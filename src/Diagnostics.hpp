#pragma once
#include <string>

namespace sys {
	// Windows : priorité Haute et/ou affinité sur les P-cores (Intel hybride). Sans effet sur macOS.
	void applyProcess(bool highPriority, bool pinPCores);
	// Vérifications Windows (Mode Jeu, plan d'alimentation, overlays). Vide sur macOS.
	std::string windowsChecks();
}
