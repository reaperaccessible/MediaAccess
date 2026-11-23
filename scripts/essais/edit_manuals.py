import os
ROOT = r'C:\Claude\MediaAccess\docs'


def edit(name, old, new, count=1):
    path = os.path.join(ROOT, name)
    b = open(path, 'rb').read().decode('utf-8')
    crlf = '\r\n' in b
    o = old.replace('\n', '\r\n') if crlf else old
    n = new.replace('\n', '\r\n') if crlf else new
    assert b.count(o) == count, (name, b.count(o), old[:80])
    b = b.replace(o, n)
    open(path, 'wb').write(b.encode('utf-8'))


FR, EN = 'manual_fr.html', 'manual_en.html'

# ---------------- chapter 4: the key, and the section
edit(FR, '''<tr><td><kbd>E</kbd></td><td>Mode répétition (off → piste → tout → off) ; ou choix direct dans <strong>Lecture → Répéter</strong> (boutons radio, mode annoncé)</td></tr>
''', '''<tr><td><kbd>E</kbd></td><td>Mode répétition (off → piste → tout → off) ; ou choix direct dans <strong>Lecture → Répéter</strong> (boutons radio, mode annoncé)</td></tr>
<tr><td><kbd>F</kbd></td><td>Activer/désactiver le fondu enchaîné entre les chansons (voir ci-dessous)</td></tr>
''')
edit(EN, '''<tr><td><kbd>E</kbd></td><td>Repeat mode (off → track → all → off); or pick directly from <strong>Playback → Repeat</strong> (radio items, mode announced)</td></tr>
''', '''<tr><td><kbd>E</kbd></td><td>Repeat mode (off → track → all → off); or pick directly from <strong>Playback → Repeat</strong> (radio items, mode announced)</td></tr>
<tr><td><kbd>F</kbd></td><td>Turn the crossfade between songs on or off (see below)</td></tr>
''')

FR_SECTION = '''<h3>D'une chanson à l'autre : le fondu enchaîné</h3>
<p>Dans une liste de lecture ou un dossier de fichiers audio, MediaAccess peut fondre la fin d'une chanson dans la suivante, comme à la radio : quelques secondes avant la fin, la suivante monte pendant que la première descend. <kbd>F</kbd> allume ou éteint le fondu enchaîné et annonce « Fondu enchaîné activé » ou « Fondu enchaîné désactivé ». La même commande est une case à cocher du menu <strong>Lecture</strong>, et du menu contextuel de la fenêtre principale (touche <kbd>Applications</kbd> ou <kbd>Maj</kbd>+<kbd>F10</kbd>), qui donne aussi la lecture aléatoire (<kbd>H</kbd>) et le mode répétition (<kbd>E</kbd>). Le fondu enchaîné est éteint au premier lancement ; ses réglages sont dans l'onglet <strong>Fondu enchaîné</strong> des Options (<a href="#options">section 22</a>).</p>
<ul>
  <li><strong>La durée et la forme.</strong> Le fondu dure 6 secondes par défaut, de 1 à 15. C'est la durée que vous entendez, même quand le tempo ou la vitesse sont changés, et jamais plus que la moitié de la plus courte des deux chansons. La forme douce garde le même niveau tout au long du fondu ; la forme linéaire laisse un léger creux au milieu.</li>
  <li><strong>Le silence ne compte pas.</strong> MediaAccess mesure, en arrière-plan, le silence à la fin de la chanson en cours et au début de la suivante : le fondu commence là où la musique s'arrête vraiment, et la suivante démarre là où sa musique commence.</li>
  <li><strong>Les albums sans pause.</strong> Deux pistes qui se suivent dans un même album, quand la musique ne s'arrête pas entre elles (un concert, un disque mixé, un opéra), s'enchaînent sans fondu et sans blanc. Les pistes d'un CD audio s'enchaînent toujours ainsi.</li>
  <li><strong>Le même volume pour toutes les chansons.</strong> MediaAccess peut jouer les chansons à un volume comparable, grâce au gain ReplayGain que beaucoup de programmes écrivent dans les fichiers, ou grâce à l'analyse que vous lancez depuis la liste de lecture (<a href="#playlists">section 9</a>). Ce réglage marche aussi quand le fondu enchaîné est éteint.</li>
  <li><strong>Les gestes.</strong> Quand le fondu enchaîné est allumé, la pause, l'arrêt, la piste suivante ou précédente et la reprise font un fondu court, d'une demi-seconde par défaut, au lieu d'une coupure sèche. Avec le « Volume hérité » (Options → Avancé), ils coupent net.</li>
</ul>
<p>Pendant le fondu, la chanson qui monte est déjà la chanson en cours : son titre est annoncé une fois, au début du fondu, et le temps, les déplacements et les étiquettes parlent d'elle. Une touche pendant le fondu (pause, déplacement, piste suivante…) le termine : la chanson qui sortait s'éteint en un fondu court. Avant le fondu, le temps restant compte toujours jusqu'à la fin du fichier. Les effets, le tempo et l'enregistrement passent d'une chanson à l'autre sans coupure.</p>
<p>Il n'y a jamais de fondu enchaîné quand l'avance automatique est coupée, en répétition d'une seule piste, avec une boucle A-B active, vers une vidéo, une adresse web ou un fichier qui reprend à une position mémorisée, ni pour ce qui est lancé depuis les fenêtres des podcasts, de YouTube, de la radio ou des livres. Ce fondu n'a rien à voir avec celui de la minuterie de sommeil (<a href="#minuterie">section 27</a>).</p>

<h3>Aller près de la fin</h3>'''
EN_SECTION = '''<h3>From one song to the next: the crossfade</h3>
<p>In a playlist or a folder of audio files, MediaAccess can fade the end of a song into the next one, as on the radio: a few seconds before the end, the next song rises while the first one goes down. <kbd>F</kbd> turns the crossfade on or off and announces "Crossfade on" or "Crossfade off". The same command is a check item of the <strong>Playback</strong> menu, and of the main window's context menu (<kbd>Applications</kbd> key or <kbd>Shift</kbd>+<kbd>F10</kbd>), which also offers shuffle (<kbd>H</kbd>) and the repeat mode (<kbd>E</kbd>). The crossfade is off at first launch; its settings are in the <strong>Crossfade</strong> tab of the Options (<a href="#options">section 22</a>).</p>
<ul>
  <li><strong>Duration and shape.</strong> The fade lasts 6 seconds by default, from 1 to 15. This is the duration you hear, even when the tempo or the rate is changed, and never more than half of the shorter of the two songs. The smooth shape keeps the same level all through the fade; the linear shape leaves a slight dip in the middle.</li>
  <li><strong>Silence does not count.</strong> MediaAccess measures, in the background, the silence at the end of the current song and at the start of the next one: the fade begins where the music really stops, and the next song starts where its music begins.</li>
  <li><strong>Albums without pauses.</strong> Two tracks that follow each other in the same album, when the music does not stop between them (a concert, a mixed record, an opera), are joined with no fade and no gap. The tracks of an audio CD are always joined that way.</li>
  <li><strong>The same volume for every song.</strong> MediaAccess can play the songs at a comparable volume, with the ReplayGain gain many programs write into the files, or with the analysis you start from the playlist (<a href="#playlists">section 9</a>). This setting also works when the crossfade is off.</li>
  <li><strong>Gestures.</strong> When the crossfade is on, pause, stop, next or previous track and resume make a short fade, half a second by default, instead of a sharp cut. With "Legacy volume" (Options → Advanced), they cut as before.</li>
</ul>
<p>During the fade, the rising song is already the current song: its title is announced once, at the start of the fade, and the time, the seeks and the tags are about it. A key during the fade (pause, seek, next track…) ends it: the song going out goes down in a short fade. Before the fade, the remaining time still counts to the end of the file. Effects, tempo and recording go from one song to the next without a break.</p>
<p>There is never a crossfade when auto-advance is off, when one track is repeated, with an active A-B loop, towards a video, a web address or a file that resumes at a remembered position, nor for what is started from the podcast, YouTube, radio or book windows. This fade has nothing to do with the one of the sleep timer (<a href="#sleep-timer">section 27</a>).</p>

<h3>Jump near the end</h3>'''
edit(FR, '<h3>Aller près de la fin</h3>', FR_SECTION)
edit(EN, '<h3>Jump near the end</h3>', EN_SECTION)

# ---------------- chapter 9: keys, analysis
edit(FR, '''<tr><td><kbd>Alt</kbd>+<kbd>↑</kbd> / <kbd>Alt</kbd>+<kbd>↓</kbd></td><td>Réorganiser les pistes sélectionnées</td></tr>
<tr><td><kbd>Échap</kbd></td><td>Fermer la fenêtre</td></tr>''', '''<tr><td><kbd>Alt</kbd>+<kbd>↑</kbd> / <kbd>Alt</kbd>+<kbd>↓</kbd></td><td>Réorganiser les pistes sélectionnées</td></tr>
<tr><td><kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>A</kbd></td><td>Analyser le volume des pistes, ou arrêter l'analyse (voir plus bas)</td></tr>
<tr><td><kbd>Ctrl</kbd>+<kbd>I</kbd></td><td>Annoncer la progression de l'analyse du volume</td></tr>
<tr><td><kbd>Applications</kbd> ou <kbd>Maj</kbd>+<kbd>F10</kbd></td><td>Dans la liste des pistes : menu contextuel de l'analyse du volume</td></tr>
<tr><td><kbd>Échap</kbd></td><td>Fermer la fenêtre</td></tr>''')
edit(EN, '''<tr><td><kbd>Alt</kbd>+<kbd>↑</kbd> / <kbd>Alt</kbd>+<kbd>↓</kbd></td><td>Reorder the selected tracks</td></tr>
<tr><td><kbd>Esc</kbd></td><td>Close the window</td></tr>''', '''<tr><td><kbd>Alt</kbd>+<kbd>↑</kbd> / <kbd>Alt</kbd>+<kbd>↓</kbd></td><td>Reorder the selected tracks</td></tr>
<tr><td><kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>A</kbd></td><td>Analyse the volume of the tracks, or stop the analysis (see below)</td></tr>
<tr><td><kbd>Ctrl</kbd>+<kbd>I</kbd></td><td>Announce the progress of the volume analysis</td></tr>
<tr><td><kbd>Applications</kbd> or <kbd>Shift</kbd>+<kbd>F10</kbd></td><td>In the track list: context menu of the volume analysis</td></tr>
<tr><td><kbd>Esc</kbd></td><td>Close the window</td></tr>''')
edit(FR, 'volume, sourdine. Aucun raccourci n\'est assigné d\'office. Pour ne pas gêner',
     'volume, sourdine. Aucun de ces raccourcis n\'est assigné d\'office (seuls ceux de l\'analyse du volume le sont). Pour ne pas gêner')
edit(EN, 'volume up or down, mute. No shortcut is assigned by default. So as not to',
     'volume up or down, mute. None of these is assigned by default (only the volume analysis ones are). So as not to')
edit(FR, '''<p>Arriver au bord d'une liste n'est jamais muet : <kbd>↑</kbd> sur la première ligne annonce «&nbsp;Premier,&nbsp;» suivi de la ligne, <kbd>↓</kbd> sur la dernière annonce «&nbsp;Dernier,&nbsp;».</p>
''', '''<p>Arriver au bord d'une liste n'est jamais muet : <kbd>↑</kbd> sur la première ligne annonce «&nbsp;Premier,&nbsp;» suivi de la ligne, <kbd>↓</kbd> sur la dernière annonce «&nbsp;Dernier,&nbsp;».</p>

<h3>Analyser le volume des pistes</h3>
<p>Pour que <strong>Options → Fondu enchaîné → Égaliser le volume</strong> joue au même volume des fichiers qui n'ont pas de gain ReplayGain, MediaAccess doit d'abord mesurer leur volume. Dans la liste des pistes, <kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>A</kbd> analyse les pistes affichées : MediaAccess annonce par exemple «&nbsp;Analyse du volume de 42 pistes&nbsp;», travaille en arrière-plan sans gêner la lecture, puis dit le résultat une seule fois, «&nbsp;42 pistes analysées&nbsp;». <kbd>Ctrl</kbd>+<kbd>I</kbd> dit où en est l'analyse ; <kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>A</kbd> une seconde fois l'arrête. Les deux commandes sont aussi dans le menu contextuel de la liste (touche <kbd>Applications</kbd> ou <kbd>Maj</kbd>+<kbd>F10</kbd>).</p>
<p>Le résultat est gardé : une piste analysée ne l'est plus, tant que son fichier ne change pas, et une piste qui a déjà son gain ReplayGain n'a pas besoin de l'être. Les pistes d'un même album et d'un même dossier, analysées ensemble, reçoivent aussi un gain d'album. MediaAccess ne lance jamais cette analyse de lui-même.</p>
''')
edit(EN, '''<p>Reaching the edge of a list is never silent: <kbd>↑</kbd> on the first line announces "First," followed by the line, <kbd>↓</kbd> on the last line announces "Last,".</p>
''', '''<p>Reaching the edge of a list is never silent: <kbd>↑</kbd> on the first line announces "First," followed by the line, <kbd>↓</kbd> on the last line announces "Last,".</p>

<h3>Analysing the volume of the tracks</h3>
<p>For <strong>Options → Crossfade → Even out the volume</strong> to play files that have no ReplayGain gain at the same volume, MediaAccess first has to measure their volume. In the track list, <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>A</kbd> analyses the tracks shown: MediaAccess announces for example "Analysing the volume of 42 tracks", works in the background without disturbing playback, then says the result once, "42 tracks analysed". <kbd>Ctrl</kbd>+<kbd>I</kbd> says how far the analysis is; <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>A</kbd> a second time stops it. Both commands are also in the list's context menu (<kbd>Applications</kbd> key or <kbd>Shift</kbd>+<kbd>F10</kbd>).</p>
<p>The result is kept: an analysed track is not analysed again as long as its file does not change, and a track that already has its ReplayGain gain does not need to be. The tracks of the same album and the same folder, analysed together, also get an album gain. MediaAccess never starts this analysis by itself.</p>
''')

# ---------------- chapter 14: recording across songs
edit(FR, '''<p><kbd>R</kbd> démarre/arrête l'enregistrement de la sortie audio.</p>''',
     '''<p><kbd>R</kbd> démarre/arrête l'enregistrement de la sortie audio. Dans une liste de fichiers audio, l'enregistrement continue d'une chanson à l'autre, fondus enchaînés compris (le fondu court des gestes, lui, n'y est pas).</p>''')
edit(EN, '''<p><kbd>R</kbd> starts/stops recording the audio output.</p>''',
     '''<p><kbd>R</kbd> starts/stops recording the audio output. In a list of audio files, the recording goes on from one song to the next, crossfades included (the short fade of the gestures is not in it).</p>''')

# ---------------- chapter 15: CD tracks
edit(FR, '''<kbd>B</kbd> et <kbd>Z</kbd> passent à la piste suivante ou précédente ; l'avance, le retour, le volume, les effets et les annonces du temps fonctionnent comme pour un fichier.</p>''',
     '''<kbd>B</kbd> et <kbd>Z</kbd> passent à la piste suivante ou précédente ; l'avance, le retour, le volume, les effets et les annonces du temps fonctionnent comme pour un fichier. Quand le fondu enchaîné est allumé (<kbd>F</kbd>), les pistes s'enchaînent sans blanc, et jamais avec un fondu, comme sur une platine.</p>''')
edit(EN, '''<kbd>B</kbd> and <kbd>Z</kbd> go to the next or previous track; seeking, volume, effects and time announcements work as for a file.</p>''',
     '''<kbd>B</kbd> and <kbd>Z</kbd> go to the next or previous track; seeking, volume, effects and time announcements work as for a file. When the crossfade is on (<kbd>F</kbd>), the tracks follow each other with no gap, and never with a fade, as on a CD player.</p>''')

# ---------------- chapter 22: the tab
edit(FR, 'ouvre les préférences. Douze onglets.', 'ouvre les préférences. Quatorze onglets.')
edit(EN, 'opens preferences. Twelve tabs.', 'opens preferences. Fourteen tabs.')
edit(FR, '''<h3>Onglet MIDI</h3>
<p>Voir <a href="#midi">section 16</a>.</p>
</section>''', '''<h3>Onglet MIDI</h3>
<p>Voir <a href="#midi">section 16</a>.</p>

<h3>Onglet Livres</h3>
<p>Voir <a href="#livres">section 26</a>.</p>

<h3>Onglet Fondu enchaîné</h3>
<p>Le passage d'une chanson à l'autre, expliqué à la <a href="#audio">section 4</a> :</p>
<ul>
  <li><strong>Fondu enchaîné entre les chansons</strong> : la même chose que la touche <kbd>F</kbd>.</li>
  <li><strong>Durée du fondu enchaîné</strong> : de 1 à 15 secondes (6 par défaut).</li>
  <li><strong>Forme du fondu enchaîné</strong> : Douce (niveau constant) ou Linéaire.</li>
  <li><strong>Sauter le silence entre les chansons</strong> (activé par défaut) et <strong>Seuil du silence</strong> : de −40 à −70 dB (−50 par défaut) ; ce qui est plus faible que le seuil compte comme du silence.</li>
  <li><strong>Pas de fondu enchaîné entre les pistes d'un même album</strong> (activé par défaut) : les pistes d'un album sans pause s'enchaînent sans fondu et sans blanc.</li>
  <li><strong>Égaliser le volume</strong> : Non (par défaut), Gain de la piste (chaque chanson au même volume) ou Gain de l'album (les écarts voulus entre les pistes d'un album sont gardés) ; <strong>Préamplification</strong> : de −6 à +6 dB, ajoutée au gain. Un gain qui monte le volume s'arrête toujours avant la saturation.</li>
  <li><strong>Fondu enchaîné des gestes</strong> : Aucun (coupure sèche), ou de 0,25 à 2 secondes (0,5 par défaut).</li>
</ul>
</section>''')
edit(EN, '''<h3>MIDI tab</h3>
<p>See <a href="#midi">section 16</a>.</p>
</section>''', '''<h3>MIDI tab</h3>
<p>See <a href="#midi">section 16</a>.</p>

<h3>Books tab</h3>
<p>See <a href="#books">section 26</a>.</p>

<h3>Crossfade tab</h3>
<p>Going from one song to the next, explained in <a href="#audio">section 4</a>:</p>
<ul>
  <li><strong>Crossfade between songs</strong>: the same as the <kbd>F</kbd> key.</li>
  <li><strong>Crossfade duration</strong>: from 1 to 15 seconds (6 by default).</li>
  <li><strong>Crossfade shape</strong>: Smooth (constant level) or Linear.</li>
  <li><strong>Skip the silence between songs</strong> (on by default) and <strong>Silence threshold</strong>: from −40 to −70 dB (−50 by default); anything quieter than the threshold counts as silence.</li>
  <li><strong>No crossfade between the tracks of the same album</strong> (on by default): the tracks of an album without pauses are joined with no fade and no gap.</li>
  <li><strong>Even out the volume</strong>: No (default), Track gain (every song at the same volume) or Album gain (the intended differences between the tracks of an album are kept); <strong>Preamplification</strong>: from −6 to +6 dB, added to the gain. A gain that raises the volume always stops before clipping.</li>
  <li><strong>Gesture crossfade</strong>: None (sharp cut), or from 0.25 to 2 seconds (0.5 by default).</li>
</ul>
</section>''')

# ---------------- chapter 23: announcements
edit(FR, '<li>Mode répétition, lecture aléatoire, muet, enregistrement (à chaque bascule)</li>',
     '<li>Mode répétition, lecture aléatoire, fondu enchaîné, muet, enregistrement (à chaque bascule)</li>')
edit(EN, '<li>Repeat mode, shuffle, mute, recording (on every toggle)</li>',
     '<li>Repeat mode, shuffle, crossfade, mute, recording (on every toggle)</li>')

# ---------------- chapter 27: sleep timer fade vs crossfade
edit(FR, 'Sans le fondu, l\'arrêt est instantané.</p>',
     'Sans le fondu, l\'arrêt est instantané. Ce fondu de la minuterie est distinct du fondu enchaîné entre les chansons (<a href="#audio">section 4</a>), qui se règle dans son propre onglet.</p>')
edit(EN, 'Without the fade-out, the stop is instant.</p>',
     'Without the fade-out, the stop is instant. This sleep-timer fade is separate from the crossfade between songs (<a href="#audio">section 4</a>), which has its own tab.</p>')

# ---------------- chapter 28: reference
edit(FR, '''<tr><td><kbd>E</kbd></td><td>Mode répétition</td></tr>
''', '''<tr><td><kbd>E</kbd></td><td>Mode répétition</td></tr>
<tr><td><kbd>F</kbd></td><td>Fondu enchaîné</td></tr>
''')
edit(EN, '''<tr><td><kbd>E</kbd></td><td>Repeat mode</td></tr>
''', '''<tr><td><kbd>E</kbd></td><td>Repeat mode</td></tr>
<tr><td><kbd>F</kbd></td><td>Crossfade</td></tr>
''')
edit(FR, '<h3>Extraction de CD audio</h3>', '''<h3>Gestionnaire de listes de lecture</h3>
<table>
<caption>Raccourcis du gestionnaire de listes de lecture</caption>
<thead><tr><th>Raccourci</th><th>Action</th></tr></thead>
<tbody>
<tr><td><kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>A</kbd></td><td>Analyser le volume des pistes / Arrêter</td></tr>
<tr><td><kbd>Ctrl</kbd>+<kbd>I</kbd></td><td>Annoncer la progression de l'analyse du volume</td></tr>
</tbody>
</table>

<h3>Extraction de CD audio</h3>''')
edit(EN, '<h3>Audio CD extraction</h3>', '''<h3>Playlist manager</h3>
<table>
<caption>Playlist manager shortcuts</caption>
<thead><tr><th>Shortcut</th><th>Action</th></tr></thead>
<tbody>
<tr><td><kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>A</kbd></td><td>Analyse the volume of the tracks / Stop</td></tr>
<tr><td><kbd>Ctrl</kbd>+<kbd>I</kbd></td><td>Announce the progress of the volume analysis</td></tr>
</tbody>
</table>

<h3>Audio CD extraction</h3>''')
print('ok')
