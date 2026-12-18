#include "Optimizer.hpp"
#include "Diagnostics.hpp"
#include "GameVars.hpp"
#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace opt {
	State& state() {
		static State s;
		return s;
	}

	static void setInterval(double interval) {
		CCDirector::get()->setAnimationInterval(interval);
		state().lastSet = interval;
	}

	// Mémorise l'intervalle choisi par le joueur (si GD l'a changé sans nous)
	static void syncOrig() {
		auto& s = state();
		double cur = CCDirector::get()->getAnimationInterval();
		if (s.origInterval <= 0 || std::abs(cur - s.lastSet) > 1e-9) s.origInterval = cur;
	}

	void refresh() {
		auto* mod = Mod::get();
		auto& s = state();
		bool enabled = mod->getSettingValue<bool>("optimizer-enabled");
		bool onlyIntel = mod->getSettingValue<bool>("only-intel");

		// ---- CPU ----
		if (!s.cpuDetected) {
			s.cpuBrand = cpu::brand();
			s.cpuVendor = cpu::vendor();
			s.cpuIsIntel = cpu::isIntel();
			s.hybrid = cpu::isHybrid();
			s.cpuDetected = true;
			log::info("CPU detecte : '{}' (vendor '{}', Intel : {}, hybride : {})", s.cpuBrand, s.cpuVendor, s.cpuIsIntel, s.hybrid);
		}
		auto cpuSel = mod->getSettingValue<std::string>("cpu-model");
		s.cpuModel = (cpuSel == "auto") ? (s.cpuIsIntel ? cpu::detect(s.cpuBrand) : nullptr) : cpu::findByName(cpuSel);
		auto cls = s.cpuModel ? s.cpuModel->cls : cpu::Cls::CoreMid;
		if (cpuSel == "auto" && s.hybrid && (cls == cpu::Cls::CoreMid || cls == cpu::Cls::CoreOld)) cls = cpu::Cls::CoreHybrid;
		s.cpuCls = cls;
		s.cpuProfile = cpu::profileFor(cls);
		s.cpuActive = enabled && (s.cpuIsIntel || !onlyIntel);

		// ---- GPU (nécessite le contexte OpenGL, dispo dès MenuLayer) ----
		if (!s.detected) {
			s.renderer = gpu::detectRenderer();
			s.gpuIsIntel = gpu::isIntel();
			s.detected = true;
			log::info("GPU detecte : '{}' (Intel : {})", s.renderer, s.gpuIsIntel);
		}
		s.gpuActive = enabled && (s.gpuIsIntel || !onlyIntel);

		auto sel = mod->getSettingValue<std::string>("gpu-model");
		s.gpuModel = (sel == "auto") ? gpu::findModel(s.renderer) : gpu::findByName(sel);
		if (mod->getSettingValue<bool>("gpu-cores-auto")) s.cores = s.gpuModel ? s.gpuModel->cores : 24;
		else s.cores = (int)std::clamp<int64_t>(mod->getSettingValue<int64_t>("gpu-cores"), 4, 512);
		s.profile = gpu::profileFor(s.cores);

		if (mod->getSettingValue<bool>("particles-auto")) s.particleScale = s.profile.particleScale;
		else s.particleScale = std::clamp<int64_t>(mod->getSettingValue<int64_t>("particles-percent"), 0, 100) / 100.f;
	}

	// ---- Réglages internes de GD + Windows (appliqués au démarrage et à chaque changement de réglage) ----
	static void applyCpuStuff() {
		auto& s = state();
		if (!s.cpuActive || !s.varsDirty) return;
		s.varsDirty = false;
		auto* mod = Mod::get();
		auto* gm = GameManager::get();

		if (mod->getSettingValue<bool>("smooth-fix-off")) gm->setGameVariable(gamevars::SMOOTH_FIX, false);

		auto ldm = mod->getSettingValue<std::string>("ldm");
		bool weakGpu = s.gpuActive && static_cast<int>(s.profile.tier) <= static_cast<int>(gpu::Tier::Low);
		if (ldm == "on" || (ldm == "auto" && (s.cpuProfile.ldmAuto || weakGpu))) gm->setGameVariable(gamevars::LDM, true);
		else if (ldm == "off") gm->setGameVariable(gamevars::LDM, false);

		static bool prioDone = false, pinDone = false;
		bool prio = mod->getSettingValue<bool>("high-priority") && !prioDone;
		bool pin = mod->getSettingValue<bool>("pin-pcores") && s.hybrid && !pinDone;
		if (prio || pin) {
			sys::applyProcess(prio, pin);
			prioDone |= prio;
			pinDone |= pin;
		}
	}

	static void applyGL() {
		if (state().gpuActive && state().profile.disableDepth) CCDirector::get()->setDepthTest(false);
	}

	static void applyVsync() {
#ifdef GEODE_IS_WINDOWS
		if (!state().active()) return;
		auto v = Mod::get()->getSettingValue<std::string>("vsync");
		if (v == "auto") return;
		CCApplication::sharedApplication()->toggleVerticalSync(v == "on");
#endif
	}

	// Intervalle (secondes/frame) en jeu
	static double gameInterval() {
		auto& s = state();
		auto* mod = Mod::get();
		int fps = (int)mod->getSettingValue<int64_t>("game-fps");
		if (fps > 0) return 1.0 / fps;
		double iv = s.origInterval;
		if (s.cpuActive && mod->getSettingValue<bool>("fps-auto-cap")) iv = std::max(iv, 1.0 / s.cpuProfile.fpsCap);
		return iv;
	}

	void applyMenu() {
		refresh();
		auto& s = state();
		s.inGame = false;
		syncOrig();
		if (!s.active()) return setInterval(s.origInterval);

		applyCpuStuff();
		double iv = gameInterval();
		int fps = (int)Mod::get()->getSettingValue<int64_t>("menu-fps");
		if (fps <= 0 && s.gpuActive) fps = s.profile.menuFps;
		if (fps > 0) iv = std::max(iv, 1.0 / fps);
		setInterval(iv);
		applyGL();
		applyVsync();
	}

	void applyGame() {
		refresh();
		auto& s = state();
		s.inGame = true;
		syncOrig();
		if (!s.active()) return setInterval(s.origInterval);

		applyCpuStuff();
		setInterval(gameInterval());
		applyGL();
		applyVsync();
	}

	void applyCurrent() {
		if (!state().detected) return; // pas encore de contexte GL
		state().varsDirty = true;
		state().inGame ? applyGame() : applyMenu();
	}

	std::string summary() {
		auto& s = state();
		if (!s.active()) return "Intel Optimizer : inactif";
		return fmt::format("CPU : {} - {}\nGPU : {} - {} coeurs - profil {}",
			s.cpuBrand.empty() ? "inconnu" : s.cpuBrand, cpu::clsName(s.cpuCls),
			s.renderer.empty() ? "inconnu" : s.renderer, s.cores, gpu::tierName(s.profile.tier));
	}

	std::string diagnostic() {
		auto& s = state();
		std::string o = "## Matériel détecté\n";
		o += fmt::format("- **CPU** : {} ({})\n", s.cpuBrand.empty() ? "inconnu" : s.cpuBrand, s.cpuIsIntel ? "Intel" : "non Intel");
		o += fmt::format("- Famille retenue : {} — classe « {} »{}\n",
			s.cpuModel ? s.cpuModel->name : "non reconnue", cpu::clsName(s.cpuCls), s.hybrid ? " — **hybride P/E-cores détecté**" : "");
		o += fmt::format("- **GPU** : {} ({})\n", s.renderer.empty() ? "inconnu" : s.renderer, s.gpuIsIntel ? "Intel" : "non Intel");
		o += fmt::format("- Cœurs GPU retenus : {} — profil {}\n\n", s.cores, gpu::tierName(s.profile.tier));

		o += sys::windowsChecks();

		o += "\n## Ce que le mod applique\n"
			"- Smooth Fix désactivé, LDM automatique selon le CPU/GPU\n"
			"- Plafond FPS propre si FPS illimités (240 ou 360), FPS menus limités sur GPU faible/moyen\n"
			"- Particules réduites selon le profil GPU, depth test coupé\n"
			"- Option : priorité Haute et P-cores (Windows, désactivées par défaut)\n\n"
			"## À faire toi-même (impossible depuis un mod)\n"
			"- Activer le **profil XMP/EXPO** de la RAM dans le BIOS\n"
			"- Surveiller les températures CPU (thermal throttling vers 95-100 °C)\n"
			"- Désactiver l'accélération matérielle / l'overlay de Discord, Steam, NVIDIA App, Xbox Game Bar\n"
			"- Installer le mod **CBF (Click Between Frames)** depuis l'index Geode pour réduire l'input lag\n"
			"- Garder la souris à 1000 Hz (2000 Hz max) ; **ne pas** désactiver Hyper-Threading, C-States ni E-cores\n"
			"- Ne jamais utiliser la priorité « Temps réel »\n";
		return o;
	}
}
