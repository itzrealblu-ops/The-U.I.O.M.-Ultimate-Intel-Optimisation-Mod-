#pragma once
#include <string>
#include <vector>

namespace cpu {
	enum class Cls { Legacy, CoreOld, CoreMid, CoreHybrid, LowPower, Workstation, Server };

	struct Model {
		const char* name;
		Cls cls;
		int gen; // génération pour les Core i3/i5/i7/i9, sinon 0
	};

	struct Profile {
		bool ldmAuto; // active le LDM automatiquement
		int fpsCap;   // plafond propre appliqué si FPS "illimités"
	};

	std::string brand();
	std::string vendor();
	bool isIntel();
	bool isHybrid(); // vrai si P-cores + E-cores (Windows)

	std::vector<Model> const& models();
	const Model* findByName(std::string const& name);
	const Model* detect(std::string const& brand);
	Profile profileFor(Cls c);
	const char* clsName(Cls c);
}
