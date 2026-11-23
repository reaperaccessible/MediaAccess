MEM = r'C:\Claude\MediaAccess\Mémoire\project_mediaaccess_fondu_enchaine.md'
IDX = r'C:\Claude\MediaAccess\Mémoire\MEMORY.md'
b = open(MEM, encoding='utf-8').read()
i = b.index('description: "')
j = b.index('"\n', i)
b = b[:i] + 'description: "Fondu enchaîné : phases 1 à 7 FAITES le 2026-11-23 (commits 4a8fdae à 54984d5, rien de poussé), version 2.79 et installateur Output\\\\MediaAccessInstaller_2.79.exe prêts, NON publiés ; restent JAWS (Lee), les choix à confirmer par Lee et le gain à l\'extraction de CD"' + b[j + 1:]
add = r'''**Phase 7 FAITE le 2026-11-23**, commit local `54984d5` « 2.79 » : version 2.79 (`version.h`, `MediaAccess.rc`), manuels FR et EN (chapitres 4, 9, 14, 15, 22, 23, 27, 28), journal 2.79 bilingue, `validate_keymaps.py` passe, installateur `Output\MediaAccessInstaller_2.79.exe` (et le miroir `MediaAccessInstaller.exe`) compilé APRÈS le commit (porte 54984d5). **Rien de poussé, rien de publié, catalogue non touché.** Le `MediaAccessInstaller_2.78.exe` publié est intact dans `Output\` (copie aussi dans `tmp\fondu\output_backup\`).

**À confirmer par Lee (choix faits sans lui)** : fondu éteint par défaut ; album continu, CD sans blanc et fondu des gestes seulement quand F est allumé ; Égaliser le volume indépendant de F, « Non » par défaut ; fondu des gestes par glissement de `BASS_ATTRIB_VOL` (écart au plan, section 14 du plan), coupure nette en volume ancien mode. **Question posée, sans réponse** : écrire le gain ReplayGain pendant l'extraction de CD (rien n'est fait ; un oui = du code de plus, puis recompiler l'installateur après le commit).

**Pas essayé** : JAWS (Lee) ; la visite au clavier de l'onglet complet des Options avec NVDA (Lee utilisait la machine : la garde du premier plan a arrêté l'essai) ; l'arrêt et la progression d'une analyse en cours ; le gain d'album ; Opus R128 et MP4 ReplayGain ; la position mémorisée de la suivante.'''
b = b.replace('**How to apply:**', add + '\n\n**How to apply:**')
open(MEM, 'w', encoding='utf-8').write(b)
x = open(IDX, encoding='utf-8').read()
old = [l for l in x.split('\n') if l.startswith('- [Fondu enchaîné]')][0]
x = x.replace(old, "- [Fondu enchaîné](project_mediaaccess_fondu_enchaine.md) — phases 1 à 7 faites le 2026-11-23 (jusqu'à 54984d5, non poussé) ; 2.79 et son installateur prêts, non publiés ; JAWS, choix à confirmer et gain à l'extraction en attente de Lee.")
open(IDX, 'w', encoding='utf-8').write(x)
print('ok')
