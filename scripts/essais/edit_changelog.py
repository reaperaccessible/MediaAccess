import os
ROOT = r'C:\Claude\MediaAccess\docs'


def edit(name, old, new):
    path = os.path.join(ROOT, name)
    b = open(path, 'rb').read().decode('utf-8')
    crlf = '\r\n' in b
    o = old.replace('\n', '\r\n') if crlf else old
    n = new.replace('\n', '\r\n') if crlf else new
    assert b.count(o) == 1, (name, b.count(o))
    b = b.replace(o, n)
    open(path, 'wb').write(b.encode('utf-8'))


edit('changelog_fr.html', '<h2>Version 2.78</h2>', '''<h2>Version 2.79</h2>
<p>Nouveau : le <strong>fondu enchaîné</strong>, comme à la radio. Dans une liste de lecture ou un dossier de fichiers audio, la fin d'une chanson descend pendant que la suivante monte. <kbd>F</kbd> l'allume ou l'éteint (« Fondu enchaîné activé », « Fondu enchaîné désactivé ») ; la même case est dans le menu <strong>Lecture</strong>. Les réglages sont dans le nouvel onglet <strong>Fondu enchaîné</strong> des Options : la durée (de 1 à 15 secondes, 6 par défaut, celle que vous entendez même avec le tempo changé) et la forme, douce ou linéaire. Le titre de la nouvelle chanson est annoncé une fois, au début du fondu. Le fondu est éteint au départ.</p>
<p>Le fondu enchaîné saute le silence : il commence là où la musique de la chanson s'arrête vraiment, et la suivante démarre là où sa musique commence. Le seuil du silence se règle. Deux pistes d'un même album dont la musique ne s'arrête pas entre elles (concert, disque mixé, opéra) s'enchaînent sans fondu et sans blanc ; les pistes d'un CD audio aussi.</p>
<p>Nouveau : <strong>égaliser le volume</strong> des chansons (onglet Fondu enchaîné), avec le gain de la piste ou celui de l'album, et une préamplification. MediaAccess lit le gain ReplayGain écrit dans les fichiers (et le gain R128 des fichiers Opus). Pour les autres, <kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>A</kbd> dans le gestionnaire de listes de lecture analyse le volume des pistes affichées ; <kbd>Ctrl</kbd>+<kbd>I</kbd> dit où en est l'analyse, et le résultat est gardé. Un gain qui monte le volume ne sature jamais.</p>
<p>Quand le fondu enchaîné est allumé, la pause, l'arrêt, la piste suivante ou précédente et la reprise font un <strong>fondu court</strong> (une demi-seconde, réglable de 0 à 2 secondes) au lieu d'une coupure sèche.</p>
<p>Nouveau : un menu contextuel dans la fenêtre principale (touche <kbd>Applications</kbd> ou <kbd>Maj</kbd>+<kbd>F10</kbd>) : fondu enchaîné, lecture aléatoire et mode répétition, avec leur touche. Et un menu contextuel dans la liste des pistes du gestionnaire de listes de lecture, pour l'analyse du volume.</p>
<p>Correction : l'enregistrement de la sortie (touche <kbd>R</kbd>) s'arrêtait sans rien dire au changement de piste. Il continue maintenant d'une chanson à l'autre. Les effets, comme la réverbération, ne sont plus coupés net entre deux chansons.</p>
<p>Correction : avec l'algorithme de tempo Speedy, la lecture d'une piste de CD audio s'arrêtait.</p>
<h2>Version 2.78</h2>''')
edit('changelog_en.html', '<h2>Version 2.78</h2>', '''<h2>Version 2.79</h2>
<p>New: the <strong>crossfade</strong>, as on the radio. In a playlist or a folder of audio files, the end of a song goes down while the next one rises. <kbd>F</kbd> turns it on or off ("Crossfade on", "Crossfade off"); the same check item is in the <strong>Playback</strong> menu. The settings are in the new <strong>Crossfade</strong> tab of the Options: the duration (from 1 to 15 seconds, 6 by default, the one you hear even with the tempo changed) and the shape, smooth or linear. The new song's title is announced once, at the start of the fade. The crossfade is off at first.</p>
<p>The crossfade skips silence: it starts where the song's music really stops, and the next song starts where its music begins. The silence threshold can be set. Two tracks of the same album whose music does not stop between them (concert, mixed record, opera) are joined with no fade and no gap; so are the tracks of an audio CD.</p>
<p>New: <strong>even out the volume</strong> of the songs (Crossfade tab), with the track gain or the album gain, and a preamplification. MediaAccess reads the ReplayGain gain written in the files (and the R128 gain of Opus files). For the others, <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>A</kbd> in the playlist manager analyses the volume of the tracks shown; <kbd>Ctrl</kbd>+<kbd>I</kbd> says how far the analysis is, and the result is kept. A gain that raises the volume never clips.</p>
<p>When the crossfade is on, pause, stop, next or previous track and resume make a <strong>short fade</strong> (half a second, from 0 to 2 seconds) instead of a sharp cut.</p>
<p>New: a context menu in the main window (<kbd>Applications</kbd> key or <kbd>Shift</kbd>+<kbd>F10</kbd>): crossfade, shuffle and repeat mode, with their keys. And a context menu in the track list of the playlist manager, for the volume analysis.</p>
<p>Fix: recording the output (<kbd>R</kbd> key) silently stopped at a track change. It now goes on from one song to the next. Effects such as reverb are no longer cut off between two songs.</p>
<p>Fix: with the Speedy tempo algorithm, playing an audio CD track stopped.</p>
<h2>Version 2.78</h2>''')
print('ok')
