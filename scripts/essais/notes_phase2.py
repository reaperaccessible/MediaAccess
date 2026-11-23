p = r'C:\Claude\MediaAccess\docs\PLAN_FONDU_ENCHAINE.md'
b = open(p, encoding='utf-8').read()
b = b.rstrip('\n') + '''

## 10. Phase 2 faite (2026-11-23) : ce que la session de code a appris

Commit local « Crossfade, phase 2 » (abcc185), rien de poussé.

- MediaAccess règle `BASS_CONFIG_CURVE_VOL` (courbe logarithmique) : les enveloppes du mélangeur la suivent. Une valeur v vaut (v − 1) × 100 dB. Les courbes sont donc calculées en amplitude puis converties, sur 48 points.
- `BASS_MIXER_ENV_REMOVE` retire la SOURCE entière du mélangeur à la fin de l'enveloppe (silence total mesuré). Il n'est pas utilisé ; l'enveloppe de la chanson qui entre est retirée quand celle qui sort a quitté le mélangeur.
- Le décodage a environ 0,5 s d'avance sur l'écoute : un fondu prévu et encore devant la position de décodage n'est jamais replanifié (sinon il se raccourcit à chaque tic de 250 ms).
- Le fondu est éteint par défaut (`[Crossfade] Enabled=0`) : à confirmer par Lee.
- Le menu Applications de la fenêtre principale a trois lignes : « Fondu enchaîné F » (case), « Aléatoire H » (case), et le mode de répétition actuel avec E (« Répéter tout E »), avec les mots des annonces.
- Mesuré sur enregistrement : courbe douce sans creux (−3 dB chacune au milieu), linéaire −6 dB chacune, durée juste (6 s ; 3 s quand une chanson fait 6 s ; 5,3 s entendues à tempo +50 % quand la moitié de la chanson limite), aucun clic, avec SoundTouch, Speedy et Signalsmith (réverbération et écho allumés). Pas de fondu vers une vidéo, en répétition d'une piste, avec une boucle A-B, avance automatique coupée. Un geste pendant un fondu coupe net la chanson qui sort (clic attendu, corrigé par la phase 6).
- Pas essayé : la position mémorisée de la suivante (il faut un fichier de plus de 5 minutes), JAWS.
'''
open(p, 'w', encoding='utf-8').write(b + '\n')

p = r'C:\Claude\MediaAccess\Mémoire\project_mediaaccess_fondu_enchaine.md'
b = open(p, encoding='utf-8').read()
old_desc = 'description: "Fondu enchaîné automatique (comme la radio) — plan docs/PLAN_FONDU_ENCHAINE.md ; phase 1 (mélangeur, sans fondu) faite et committée le 2026-11-23 (4a8fdae, non poussé) ; phases 2 à 7 à faire"'
assert old_desc in b
b = b.replace(old_desc, 'description: "Fondu enchaîné automatique (comme la radio) — plan docs/PLAN_FONDU_ENCHAINE.md ; phases 1 (4a8fdae) et 2 (abcc185, le fondu, touche F) committées le 2026-11-23, rien de poussé ; phases 3 à 7 en cours dans une session dédiée"')
add = r'''**Phase 2 FAITE le 2026-11-23**, commit local `abcc185` : le fondu de fin de piste, `[Crossfade]` (Enabled=0 par défaut, à confirmer par Lee), onglet « Fondu enchaîné » des Options (le dernier, n° 13), touche F (`PLAYER_CROSSFADE_TOGGLE`, aussi action globale), case du menu Lecture, menu Applications de la fenêtre principale (F, H, E). Faits appris : section 10 du plan. Essais : `tmp\fondu\essai\xf_tests.py` (un lancement par cas, WM_COMMAND, enregistrement R analysé par `xf_analyse.py` et `xf_timeline.py`, journal `%LOCALAPPDATA%\MediaAccess\mediaaccess.log` lignes « Crossfade », NVDA par Speech History), `installed.py close` ferme la copie de Lee. `tmp\fondu\build.ps1 -log <nom>` compile sur 19 cœurs et remet les installateurs 2.78 publiés dans `Output\` (build_new.bat les écrase). Piège : un heredoc de l'outil Bash perd les barres obliques inverses (écrire les scripts avec l'outil d'écriture).

'''
assert '**How to apply:**' in b
b = b.replace('**How to apply:**', add + '**How to apply:**')
open(p, 'w', encoding='utf-8').write(b)
print('ok')
