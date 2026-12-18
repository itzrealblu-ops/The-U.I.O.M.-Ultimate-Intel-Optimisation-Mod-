#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCParticleSystem.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include "Optimizer.hpp"

using namespace geode::prelude;

// Applique le bon plafond FPS à chaque changement de scène (menu principal vs reste)
class $modify(OptDirector, CCDirector) {
	void willSwitchToScene(CCScene* scene) {
		CCDirector::willSwitchToScene(scene);
		if (scene && scene->getChildByType<MenuLayer>(0)) opt::applyMenu();
		else opt::applyGame();
	}
};

// Réduit l'émission de particules selon le profil GPU
class $modify(OptParticles, CCParticleSystem) {
	bool addParticle() {
		auto& s = opt::state();
		if (!s.gpuActive || s.particleScale >= 0.999f) return CCParticleSystem::addParticle();
		static float acc = 0.f;
		acc += s.particleScale;
		if (acc < 1.f) return false;
		acc -= 1.f;
		return CCParticleSystem::addParticle();
	}
};


// ---- Bouton ON/OFF (réglage "optimizer-enabled") ----
static CCMenuItemToggler* makeEnableToggle(CCObject* target, SEL_MenuHandler cb) {
	auto mk = [](char const* t, CircleBaseColor c) {
		return CircleButtonSprite::create(CCLabelBMFont::create(t, "bigFont.fnt"), c, CircleBaseSize::Small);
	};
	auto tg = CCMenuItemToggler::create(mk("OFF", CircleBaseColor::Gray), mk("ON", CircleBaseColor::Green), target, cb);
	tg->toggle(Mod::get()->getSettingValue<bool>("optimizer-enabled"));
	tg->setID("optimizer-enable-toggle"_spr);
	return tg;
}

// Dans le callback d'un toggler GD, isToggled() renvoie l'état AVANT le basculement
static bool applyToggle(CCObject* sender) {
	bool on = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
	Mod::get()->setSettingValue<bool>("optimizer-enabled", on); // déclenche opt::applyCurrent()
	opt::refresh();
	Notification::create(on ? "Intel Optimizer : ON" : "Intel Optimizer : OFF",
		on ? NotificationIcon::Success : NotificationIcon::Info, 1.5f)->show();
	return on;
}

// Menu pause : bouton ON/OFF dans le menu de droite (ou dans un coin si le menu n'existe pas)
class $modify(OptPause, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();
		auto tg = makeEnableToggle(this, menu_selector(OptPause::onEnableToggle));
		if (auto menu = this->getChildByID("right-button-menu")) {
			menu->addChild(tg);
			menu->updateLayout();
		} else {
			auto m = CCMenu::create();
			m->addChild(tg);
			m->setPosition({CCDirector::get()->getWinSize().width - 34.f, 34.f});
			this->addChild(m);
		}
	}
	void onEnableToggle(CCObject* sender) { applyToggle(sender); }
};

class $modify(OptMenu, MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;
		opt::applyMenu();
		auto& s = opt::state();

		// Notification au lancement si le processeur n'est pas Intel (une seule fois)
		static bool notified = false;
		if (!notified) {
			notified = true;
			if (!s.cpuIsIntel && Mod::get()->getSettingValue<bool>("notify-non-intel")) {
				bool only = Mod::get()->getSettingValue<bool>("only-intel");
				Notification::create(
					fmt::format("Processeur non Intel detecte ({}). Intel Optimizer est {}.",
						s.cpuBrand.empty() ? "inconnu" : s.cpuBrand,
						only ? "inactif pour le CPU (reglable dans les parametres)" : "actif quand meme"),
					NotificationIcon::Warning, 8.f
				)->show();
			}
		}

		auto label = CCLabelBMFont::create(opt::summary().c_str(), "chatFont.fnt");
		label->setScale(0.45f);
		label->setOpacity(160);
		label->setAnchorPoint({0.f, 0.f});
		label->setPosition({6.f, 4.f});
		label->setID("hw-info-label"_spr);
		this->addChild(label);

		if (auto menu = this->getChildByID("bottom-menu")) {
			auto spr = CircleButtonSprite::create(
				CCLabelBMFont::create("HW", "bigFont.fnt"), CircleBaseColor::Blue, CircleBaseSize::MediumAlt);
			auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(OptMenu::onSettings));
			btn->setID("optimizer-settings-button"_spr);
			menu->addChild(btn);

			menu->addChild(makeEnableToggle(this, menu_selector(OptMenu::onEnableToggle)));

			auto spr2 = CircleButtonSprite::create(
				CCLabelBMFont::create("?", "bigFont.fnt"), CircleBaseColor::Green, CircleBaseSize::MediumAlt);
			auto btn2 = CCMenuItemSpriteExtra::create(spr2, this, menu_selector(OptMenu::onDiag));
			btn2->setID("optimizer-diagnostic-button"_spr);
			menu->addChild(btn2);
			menu->updateLayout();
		}
		return true;
	}

	void onEnableToggle(CCObject* sender) {
		applyToggle(sender);
		if (auto l = typeinfo_cast<CCLabelBMFont*>(this->getChildByID("hw-info-label"_spr)))
			l->setString(opt::summary().c_str());
	}

	void onSettings(CCObject*) { openSettingsPopup(Mod::get()); }

	void onDiag(CCObject*) {
		MDPopup::create("Diagnostic Intel Optimizer", opt::diagnostic(), "OK")->show();
	}
};

$execute {
	listenForAllSettingChanges([](std::shared_ptr<SettingV3>) { opt::applyCurrent(); });
}
