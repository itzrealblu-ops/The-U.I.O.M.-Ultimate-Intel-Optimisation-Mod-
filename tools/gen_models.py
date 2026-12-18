#!/usr/bin/env python3
"""Génère src/CPUModels.inc et mod.json à partir d'une seule liste (évite les incohérences)."""
import json, pathlib
root = pathlib.Path(__file__).resolve().parent.parent

L, O, M, H, LP, WS, SV = "Legacy", "CoreOld", "CoreMid", "CoreHybrid", "LowPower", "Workstation", "Server"
cpus = []
def add(name, cls, gen=0): cpus.append((name, cls, gen))

# 1-5 : pré-x86, x86 historiques, Pentium/Celeron classique, Itanium, Core / Core 2
for n in ["Intel 4004","Intel 4040","Intel 8008","Intel 8080","Intel 8085","Intel iAPX 432","Intel i860","Intel i960",
          "Intel 8086","Intel 8088","Intel 80186","Intel 80188","Intel 80286","Intel 80386 / i386","Intel 80486 / i486",
          "Pentium (P5 / P54C / P55C MMX)","Pentium OverDrive","Pentium Pro","Pentium II","Pentium II Xeon","Pentium III",
          "Pentium III Xeon","Pentium 4","Pentium 4 Extreme Edition","Pentium D","Pentium Extreme Edition","Pentium M",
          "Celeron classique (2006 et avant)","Itanium (Merced)","Itanium 2",
          "Core Solo","Core Duo","Core 2 Solo","Core 2 Duo","Core 2 Quad","Core 2 Extreme","Pentium Dual-Core"]:
    add(n, L)

# 6 : Core i3/i5/i7/i9, 1re à 14e génération
codes = {1:"Nehalem / Westmere",2:"Sandy Bridge",3:"Ivy Bridge",4:"Haswell",5:"Broadwell",6:"Skylake",7:"Kaby Lake",
         8:"Coffee Lake / Whiskey Lake",9:"Coffee Lake Refresh",10:"Ice Lake / Comet Lake",11:"Tiger Lake / Rocket Lake",
         12:"Alder Lake",13:"Raptor Lake",14:"Raptor Lake Refresh"}
for g, c in codes.items():
    add(f"Core i3/i5/i7/i9 {g}{'re' if g==1 else 'e'} génération ({c})", O if g<=5 else (M if g<=11 else H), g)

# 7 : Core / Core Ultra depuis 2023
add("Core Ultra Série 1 (Meteor Lake)", H)
add("Core Série 1 (Raptor Lake-U Refresh : Core 3/5/7)", H)
add("Core Ultra Série 2 (Lunar Lake / Arrow Lake)", H)
add("Core Série 2 (Raptor Lake / Bartlett Lake)", H)
add("Core Ultra Série 3 (Panther Lake / Nova Lake)", H)

# 8 : entrée de gamme moderne
for n in ["Atom (Bonnell à Skymont)","Pentium Gold / Silver","Celeron moderne (séries G, N, J, U, Y, H)",
          "Intel Processor (N50, N95, N97, N100, N200, U300)","Core i3-N300 / N305"]:
    add(n, LP)

# 9 : stations de travail / HEDT
for n in ["Core i7/i9 Extreme Edition (HEDT)","Xeon W (W-1200 à W-3300)","Xeon w3 / w5 / w7 / w9 (Sapphire Rapids-WS)"]:
    add(n, WS)

# 10 : serveurs
for n in ["Xeon classiques (Prestonia à Dunnington)","Xeon 3000 / 5000 / 7000 (Nehalem/Westmere)","Xeon E3 / E5 / E7",
          "Xeon Scalable (Bronze / Silver / Gold / Platinum)","Xeon 6 (Sierra Forest / Granite Rapids / Clearwater Forest)",
          "Xeon D","Xeon Phi"]:
    add(n, SV)

names = [c[0] for c in cpus]
assert len(set(names)) == len(names)

inc = "".join(f'\t{{"{n}", Cls::{c}, {g}}},\n' for n, c, g in cpus)
(root/"src"/"CPUModels.inc").write_text(inc, encoding="utf-8")

gpus = ["HD Graphics 2500","HD Graphics 3000","HD Graphics 4000","HD Graphics 4200","HD Graphics 4400","HD Graphics 4600",
        "HD Graphics 5500","HD Graphics 520","HD Graphics 530","HD Graphics 620","HD Graphics 630","UHD Graphics 600",
        "UHD Graphics 605","UHD Graphics 610","UHD Graphics 620","UHD Graphics 630","UHD Graphics 730","UHD Graphics 770",
        "Iris Pro Graphics 5200","Iris Plus Graphics 640","Iris Plus Graphics 655","Iris Plus Graphics G7",
        "Iris Xe Graphics","Arc A380","Arc A750"]

def ctl(slider=False): return {"input": True, "arrows": True, "slider": slider}
mod = {
 "geode": "4.6.0",
 "gd": {"win": "2.2074", "mac": "2.2074"},
 "version": "v1.2.0",
 "id": "azzure.intel-optimizer",
 "name": "Intel Optimizer",
 "developer": "AZzure",
 "description": "Optimise Geometry Dash pour les PC Intel (CPU + GPU) : détection auto du processeur et du GPU, profils, Smooth Fix, LDM, plafond FPS, priorité / P-cores, diagnostic Windows.",
 "tags": ["performance", "utility", "enhancement"],
 "settings": {
  "optimizer-enabled": {"type":"bool","name":"Activer l'optimisation","default":True},
  "only-intel": {"type":"bool","name":"Seulement sur matériel Intel","description":"Le CPU et le GPU sont vérifiés séparément : les optimisations d'un composant non Intel restent inactives.","default":True},
  "notify-non-intel": {"type":"bool","name":"Notification si le processeur n'est pas Intel","default":True},
  "cpu-model": {"type":"string","name":"Processeur Intel","description":"<cy>auto</c> = détecté sur l'appareil. Sinon force la famille choisie (liste complète Intel, de 1971 à Core Ultra et Xeon 6).","default":"auto","one-of":["auto"]+names},
  "gpu-model": {"type":"string","name":"Carte graphique Intel","description":"<cy>auto</c> = détectée sur l'appareil.","default":"auto","one-of":["auto"]+gpus},
  "gpu-cores-auto": {"type":"bool","name":"Cœurs GPU automatiques","description":"Déduit le nombre de cœurs (unités d'exécution) du modèle détecté/choisi.","default":True},
  "gpu-cores": {"type":"int","name":"Nombre de cœurs GPU","description":"Utilisé si « Cœurs GPU automatiques » est désactivé (minimum 4).","default":24,"min":4,"max":512,"control":ctl(True)},
  "smooth-fix-off": {"type":"bool","name":"Désactiver Smooth Fix","description":"Coupe l'option de GD au démarrage (n'est pas remise automatiquement si tu décoches).","default":True},
  "ldm": {"type":"string","name":"Low Detail Mode (LDM)","description":"auto = activé sur les processeurs/GPU faibles. on/off = forcé.","default":"auto","one-of":["auto","on","off"]},
  "fps-auto-cap": {"type":"bool","name":"Plafond FPS propre (si « illimité »)","description":"Si les FPS de GD sont illimités ou trop hauts, plafonne à 240 (CPU faibles) ou 360 (autres) pour ne pas saturer le thread principal.","default":True},
  "game-fps": {"type":"int","name":"Limite FPS en jeu (manuel)","description":"0 = automatique / ne pas toucher.","default":0,"min":0,"max":1000,"control":ctl()},
  "menu-fps": {"type":"int","name":"Limite FPS dans les menus","description":"0 = automatique selon le profil GPU (60 FPS pour les GPU faibles/moyens).","default":0,"min":0,"max":360,"control":ctl()},
  "particles-auto": {"type":"bool","name":"Particules automatiques","default":True},
  "particles-percent": {"type":"int","name":"Particules (%)","description":"Utilisé si « Particules automatiques » est désactivé.","default":100,"min":0,"max":100,"control":ctl(True)},
  "vsync": {"type":"string","name":"VSync (Windows)","description":"auto = ne pas toucher.","default":"auto","one-of":["auto","on","off"]},
  "high-priority": {"type":"bool","name":"Priorité CPU Haute (Windows)","description":"Passe GD en priorité Haute (jamais Temps réel). Redémarrer GD pour annuler.","default":False},
  "pin-pcores": {"type":"bool","name":"Forcer GD sur les P-cores (Windows, Intel hybride)","description":"Équivalent de Process Lasso. Ne fait rien si le CPU n'est pas hybride. Redémarrer GD pour annuler.","default":False}
 }
}
(root/"mod.json").write_text(json.dumps(mod, ensure_ascii=False, indent="\t"), encoding="utf-8")
print(len(names), "modèles CPU")
