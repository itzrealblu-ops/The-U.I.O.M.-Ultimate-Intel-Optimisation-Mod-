#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Notification.hpp>

#include <intrin.h> // Nécessaire pour __cpuid sous Windows
#include <string>
#include <cstring>

using namespace geode::prelude;

// Fonction pour récupérer le nom complet du CPU via CPUID
std::string getCPUName() {
    int cpuInfo[4] = {-1};
    char cpuBrandString[0x40];
    memset(cpuBrandString, 0, sizeof(cpuBrandString));

    // Interrogation des informations étendues du processeur (0x80000002 à 0x80000004)
    __cpuid(cpuInfo, 0x80000002);
    memcpy(cpuBrandString, cpuInfo, sizeof(cpuInfo));

    __cpuid(cpuInfo, 0x80000003);
    memcpy(cpuBrandString + 16, cpuInfo, sizeof(cpuInfo));

    __cpuid(cpuInfo, 0x80000004);
    memcpy(cpuBrandString + 32, cpuInfo, sizeof(cpuInfo));

    return std::string(cpuBrandString);
}

// Fonction pour vérifier s'il s'agit d'un Intel Core i3
bool isIntelCoreI3() {
    std::string cpu = getCPUName();
    
    // Le nom standard d'Intel ressemble à : "12th Gen Intel(R) Core(TM) i3-12100F" ou "Intel(R) Core(TM) i3-10100"
    bool hasIntel = cpu.find("Intel") != std::string::npos;
    bool hasI3 = cpu.find("i3") != std::string::npos;

    return hasIntel && hasI3;
}

// Variable pour éviter que la notification ne s'affiche à chaque retour au menu principal
bool g_hasCheckedCPU = false;

// Hook sur l'écran titre de Geometry Dash (MenuLayer)
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        if (!g_hasCheckedCPU) {
            g_hasCheckedCPU = true;

            // Si le processeur N'EST PAS un Intel Core i3
            if (!isIntelCoreI3()) {
                Notification::create(
                    "Check if your drivers are up to date, otherwise the 'ULTIMATE INTEL OPTIMISATION MOD' may be unstable.",
                    NotificationIcon::Warning, // Icône d'avertissement jaune
                    5.0f // Durée d'affichage en secondes
                )->show();
            }
        }

        return true;
    }
};