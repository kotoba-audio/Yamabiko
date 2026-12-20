<h1 align="center">Yamabiko <sub>山彦</sub></h1>

<p align="center">
  <b>La réverbération de Kotoba Audio, habillée en Windows Vista.</b><br>
  VST3 · AU · Standalone — C++20 et JUCE 8
</p>

<p align="center">
  <a href="https://github.com/kotoba-audio/Yamabiko/actions/workflows/ci.yml"><img src="https://github.com/kotoba-audio/Yamabiko/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/JUCE-8.0.15-black" alt="JUCE 8.0.15">
  <img src="https://img.shields.io/badge/C%2B%2B-20-black" alt="C++20">
  <img src="https://img.shields.io/badge/Windows%20%C2%B7%20macOS%20%C2%B7%20Linux-black" alt="Windows, macOS, Linux">
</p>

<p align="center"><img src="docs/assets/yamabiko.png" alt="Interface de Yamabiko" width="540"></p>

---

**Yamabiko** (山彦, « l'écho de la montagne ») est une réverbération avec des fonctions qu'on croise peu. Version 0.1.0 : elle n'a pas encore été réglée à l'oreille. Ce qui est vérifié ou non : voir [RAPPORT.md](RAPPORT.md).

## Fonctions

- Quatre algorithmes : Room, Hall, Plate, Chamber.
- Pre-delay (ms ou note), Size, Decay (0,2 à 12 s), Diffusion, Width, Low cut, High cut, Mix.
- Déclin par bande (0,5x à 1,5x), Ducking, Freeze, gain de sortie.
- **Chord Purge** : vide la queue quand l'accord change. « Empty now » le fait à la main.
- **Phrase Throw** : la réverb ne s'ouvre qu'après la fin d'une phrase, sur son dernier mot ou sa dernière note.
- **Attack / Body** (case « Split ») : les transitoires vont vers la réverb C:, la tenue vers la réverb D:.
- **Tuned Tail** : la queue résonne sur les notes d'une tonalité.
- **Bounce Decay** : chaque réflexion est recompressée (16 à 6 bits).
- Au-dessus de 0 dBFS, la sortie est coupée et l'écran bleu s'affiche.

## Compilation

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

JUCE est téléchargé par CMake. Hors ligne : `-DFETCHCONTENT_SOURCE_DIR_JUCE=/chemin/vers/JUCE-8.0.15`.
Les binaires sont dans `build/Yamabiko_artefacts/Release/`. Dépendances Linux : les mêmes que Hansoku.

## Outils

```sh
# Un WAV par algorithme et par fonction, dans renders/ (signal de test, ou votre WAV en 48 kHz)
./build/tests/YamabikoRender_artefacts/Release/YamabikoRender renders [entree.wav]

# Capture de l'interface : default, mockup (état de la maquette) ou bsod
./build/tests/YamabikoSnapshot_artefacts/Release/YamabikoSnapshot ui.png 1 mockup
```

Sous Linux sans écran, préfixer par `xvfb-run -a`.

## Intégration continue

- **CI** (`ci.yml`) : compilation et tests sur Linux, macOS (Universal) et Windows, puis validation du VST3 avec [pluginval](https://github.com/Tracktion/pluginval) (niveau 5).
- **Build VST3** (`build-vst3.yml`) : à chaque push sur `main`, le VST3 est compilé pour les trois systèmes et publié dans une release `v<version>-build.<n>`.

## Arborescence

```
src/dsp/      moteur, C++ pur sans JUCE
src/plugin/   processeur, paramètres, éditeur
src/ui/       look-and-feel et panneaux (graphe, cadrans, écran bleu, fond)
tests/        tests DSP, rendu WAV, capture de l'interface
maquette/     référence de l'interface
docs/         captures
```

## Licence

Code sous licence MIT (voir `LICENSE`). JUCE est distribué sous licence AGPLv3 ou commerciale.

<p align="center"><sub>Fait par <a href="https://github.com/kotoba-audio">Kotoba Audio</a></sub></p>
