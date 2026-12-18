#pragma once
#include "CPUModels.hpp"
#include "GPUProfile.hpp"
#include <string>

namespace opt {
	struct State {
		// GPU
		bool detected = false, gpuIsIntel = false, gpuActive = false;
		std::string renderer;
		const gpu::Model* gpuModel = nullptr;
		int cores = 24;
		gpu::Profile profile{};
		float particleScale = 1.f;
		// CPU
		bool cpuDetected = false, cpuIsIntel = false, cpuActive = false, hybrid = false;
		std::string cpuBrand, cpuVendor;
		const cpu::Model* cpuModel = nullptr;
		cpu::Cls cpuCls = cpu::Cls::CoreMid;
		cpu::Profile cpuProfile{};
		// commun
		bool inGame = false, varsDirty = true;
		double origInterval = 0, lastSet = 0;

		bool active() const { return gpuActive || cpuActive; }
	};

	State& state();
	void refresh();
	void applyMenu();
	void applyGame();
	void applyCurrent(); // après un changement de réglage
	std::string summary();
	std::string diagnostic(); // markdown complet
}
