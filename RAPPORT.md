# Yamabiko 0.1.0 — rapport (16 décembre 2026)

Le VST3 et le Standalone compilent sous Linux, et les vérifications automatiques passent.
**Personne n'a encore écouté le son**, et ni macOS ni Windows n'ont été essayés.

## Les critères « Terminé quand »

| Critère | État | Preuve |
|---|---|---|
| VST3 et Standalone sans avertissement dans le code du projet | Fait (Linux, GCC 14) | Compilation propre : 0 avertissement sur `src/` et `tests/`. L'édition de liens LTO affiche ses notes habituelles (`lto-wrapper`). |
| Tests DSP | Fait | `tests/dsp_test.cpp` : stabilité, déclin, Freeze, coupure à 0 dBFS, les cinq fonctions spéciales, pré-delay, ducking, aucune allocation dans `process()`. |
| `pluginval --strictness-level 8` | Passe | VST3, tests de l'éditeur compris, avec `--validate-in-process`. Le validateur de Steinberg n'a pas été lancé (non configuré). |
| Outil de rendu WAV | Fait | 15 fichiers dans `renders/`, à écouter. |
| Capture PNG comparée à la maquette | Fait **contre le code de la maquette**, pas contre son image | `docs/ui.png`, `docs/ui-etat-maquette.png`, `docs/ui-ecran-bleu.png`. Voir plus bas. |
| RAPPORT.md | Ce fichier | |

En plus : `tests/plugin_test.cpp` vérifie Restart, Empty now, les presets, la sauvegarde d'état et le dessin de
l'éditeur à 50, 100 et 150 %. Le Standalone tourne 10 s sur un écran virtuel, sans carte son.

## Mesures

RT60 à 1 kHz (réglé → mesuré, en secondes) :

| | 0,5 | 2 | 6 |
|---|---|---|---|
| Room | 0,49 | 1,95 | 5,71 |
| Hall | 0,53 | 1,99 | 5,88 |
| Plate | 0,50 | 1,98 | 5,81 |
| Chamber | 0,48 | 1,98 | 5,85 |

Coût sur un cœur de Xeon E5-2667 v2, blocs de 256 à 48 kHz : environ 6 % en réverb simple, 10 % avec toutes les
fonctions (pire bloc : 19 %).

## Ce qui n'est pas vérifié

- **Le son à l'oreille.** Les tests mesurent des niveaux, des temps et des spectres. Ils ne disent pas si c'est beau,
  ni si les quatre algorithmes se distinguent assez pour vous.
- **macOS** (dont l'AU) et **Windows** : rien n'a été compilé. Il n'y a pas non plus de CI.
- **Un vrai DAW** et une vraie carte son.
- **Chord Purge, Phrase Throw, Attack / Body sur de la vraie musique ou de la voix** : essayés sur des signaux de
  synthèse seulement. Les seuils sont à régler à l'écoute.
- **La maquette n'a pas été affichée.** La machine n'a pas de navigateur et son installation n'a pas été autorisée.
  J'ai comparé la capture au HTML : disposition, couleurs, libellés, presets, valeurs par défaut et conversions.
  Il reste à poser les deux images côte à côte.
- **Le kanji 山彦** du titre : cette machine n'a aucune police japonaise, et aucune n'est embarquée. Le titre
  l'affiche si le système en a une (cas normal sur macOS et Windows, non vérifié). Pour le garantir, il faudrait
  embarquer un sous-ensemble de Noto Sans JP, comme Hansoku.

## Écarts avec la maquette et choix à confirmer

1. **Case « Split » ajoutée** dans Disk Management. La maquette montre à la fois un algorithme principal (Hall) et
   C: / D: (Room, Hall), sans dire lequel joue. Décochée (par défaut) : l'algorithme principal. Cochée : C: et D:,
   et les quatre boutons sont grisés.
2. **L'écran bleu suit la sortie réelle** (au-dessus de 0 dBFS), comme le demande le cahier, et non le curseur
   Output au-dessus de 0 dB comme dans la maquette.
3. Le vumètre montre le niveau réel (3 dB par segment). Le graphe de la queue reste une illustration calculée
   depuis les réglages, comme dans la maquette.
4. La barre de titre, la barre d'outils, « Search » et le bouton Démarrer sont décoratifs.
5. Police du système, donc des largeurs de texte un peu différentes d'un système à l'autre.
6. Les presets ne changent que les huit curseurs principaux, comme dans la maquette.

## Limites

- **Phrase Throw** : un mot n'est reconnu comme dernier qu'après le silence. La réverb commence donc « Gap »
  millisecondes (100 à 1000) après la fin de la phrase. Le son direct n'est pas retardé, aucune latence n'est
  déclarée. « Last word » reprend le son depuis la dernière pause d'au moins 60 ms (1,5 s au plus), « Last note »
  depuis la dernière attaque (1 s au plus). Il n'y a pas de reconnaissance de la parole. Une nouvelle phrase qui
  relance pendant la reprise peut faire un clic.
- **Chord Purge** : détection environ 0,2 à 0,3 s après le changement. Une mélodie à une seule note compte comme des
  changements d'accord. La purge est suspendue pendant Freeze.
- **Coupure à 0 dBFS** : elle vaut aussi à Mix 0 si l'entrée dépasse 0 dBFS. La sortie reste muette jusqu'à
  « Restart at 0 dB » (fenêtre ouverte) ou jusqu'à la réinitialisation du plugin par l'hôte. Un export hors ligne
  qui dépasse sera silencieux à partir de là.
- **Bounce Decay** : la troncature raccourcit un peu la queue en plus de la salir. Elle est ignorée pendant Freeze.
- **Tuned Tail** agit sur le signal réverbéré, hors de la boucle : il colore la queue sans l'allonger.
- **Résonances** : avec 16 lignes, les notes les plus favorisées ressortent d'environ 11 à 14 dB au-dessus de la
  médiane. Plate est le plus marqué : à surveiller sur les notes tenues.
- Bouger Size pendant une queue fait glisser la hauteur. Changer d'algorithme coupe la queue (fondu court).
- Stéréo vers stéréo seulement. Sans tempo de l'hôte, la synchro utilise 120 bpm.

## Écoute

`renders/` (non suivi par git) contient un signal de synthèse : coups de batterie (0–2 s), la mineur puis fa majeur
(2–6 s), une phrase de cinq notes (6,5–8 s), puis du silence. `00-dry.wav` sert de référence. Avec votre propre son :
`YamabikoRender renders ma-voix.wav` (48 kHz).

## Hors du dossier

Rien n'a été publié ni poussé. JUCE et pluginval ont été téléchargés dans `.deps/` (ignoré par git). Les premiers
lancements des outils graphiques ont créé le cache de polices habituel dans `/home/dev/.cache/fontconfig`, hors de
`/work` ; les lancements suivants ont utilisé un dossier personnel situé dans `build/`.
