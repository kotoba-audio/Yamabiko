# Yamabiko 山彦

La réverbération de Kotoba Audio. VST3 et Standalone (AU sur macOS), C++20 et JUCE 8.0.15.

Ce qui est vérifié ou non : voir [RAPPORT.md](RAPPORT.md).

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
