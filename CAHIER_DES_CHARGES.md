# Yamabiko (山彦) — réverbération, Kotoba Audio

## Stack
JUCE 8.0.15, C++20, CMake, comme `../hansoku` (même structure `src/dsp`, `src/plugin`, `src/ui`, `tests`).
UI en JUCE natif (pas de webview). Formats : VST3 et Standalone ; AU sur macOS.
`COMPANY_NAME "Kotoba Audio"`, `BUNDLE_ID com.kotobaaudio.yamabiko`, `PLUGIN_MANUFACTURER_CODE Ktba`, `PLUGIN_CODE Ymbk`.

## UI
Référence : `maquette/Main.dc.html` (720×960, textes en anglais, style Windows Vista avec touches XP).
Lire son HTML, ses styles et sa logique : positions, couleurs, libellés, presets et conversions de valeurs.
Le verre translucide devient un fond pré-dessiné. Fenêtre redimensionnable (échelle 50 à 150 %).
Logo : `maquette/kotoba-kanji.png`. Aucun logo, icône ou fond d'écran Microsoft, et pas de police Microsoft embarquée.

## Réverbération de base
- Algorithmes Room, Hall, Plate, Chamber, avec des caractères audiblement différents.
- Pre-delay (0 à 250 ms ou synchro tempo 1/64 à 1/8), Size, Decay (0,2 à 12 s), Diffusion, Width, Low cut, High cut, Mix.
- Déclin par bande Low / Mid / High (0,5x à 1,5x).
- Ducking, Freeze.

## Fonctions spéciales
1. **Chord Purge** (Recycle Bin) : vide la queue quand l'harmonie change ; sensibilité ; bouton « Empty now ».
2. **Phrase Throw** (Task Scheduler) : la réverb ne s'ouvre qu'en fin de phrase (dernier mot ou dernière note), après un silence réglable de 100 à 1000 ms. Détection en temps réel : indiquer la latence ou la limite choisie.
3. **Attack / Body** (Disk Management) : transitoires et tenue vers deux réverbs (C: et D:), algorithme au choix pour chacune, balance.
4. **Tuned Tail** (Regional Settings) : résonances de la queue accordées sur une tonalité (tonique + majeur/mineur), quantité.
5. **Bounce Decay** (NTFS Compression) : chaque réflexion est dégradée à nouveau (dans la boucle), quantité.

## Écran bleu
Si la sortie dépasse 0 dBFS : couper la queue, couper la sortie, afficher l'écran bleu.
« Restart at 0 dB » remet le gain de sortie à 0 dB et relance. Détection dans le thread audio, sans allocation ni verrou.

## Terminé quand
- VST3 et Standalone compilent sans avertissement dans le code du projet.
- Tests DSP : stabilité (aucun NaN, pas d'emballement aux réglages extrêmes), déclin mesuré proche du réglage, Freeze stable, coupure à la saturation, chaque fonction spéciale a un test.
- `pluginval --strictness-level 8` passe.
- Un outil de rendu produit des WAV de chaque algorithme et fonction, à écouter par Nathan.
- Une capture PNG de l'UI est comparée à la maquette.
- `RAPPORT.md` dit ce qui marche, ce qui n'est pas vérifié (le son à l'oreille, la version macOS) et les limites.

## Règles
Commits git réguliers dans ce dossier. Ne rien publier, ne pousser sur aucun dépôt distant, ne toucher à rien hors de `/work`.
