#pragma once
#include <string>

namespace gpu {
	struct Model {
		const char* name;
		int cores; // unités d'exécution (EU) ; pour Arc : 16 EU par cœur Xe
	};

	enum class Tier { UltraLow, Low, Medium, High };

	struct Profile {
		Tier tier;
		float particleScale; // 0..1
		bool disableDepth;   // coupe le depth test (inutile en 2D)
		int menuFps;         // 0 = ne pas limiter
	};

	std::string detectRenderer();
	bool isIntel();
	const Model* findModel(std::string const& renderer);
	const Model* findByName(std::string const& name);
	Profile profileFor(int cores);
	const char* tierName(Tier t);
}
