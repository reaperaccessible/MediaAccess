import os
ROOT = r'C:\Claude\MediaAccess\docs'


def edit(name, old, new):
    path = os.path.join(ROOT, name)
    b = open(path, 'rb').read().decode('utf-8')
    crlf = '\r\n' in b
    o = old.replace('\n', '\r\n') if crlf else old
    n = new.replace('\n', '\r\n') if crlf else new
    assert b.count(o) == 1, (name, b.count(o), old[:70])
    open(path, 'wb').write(b.replace(o, n).encode('utf-8'))


FR, EN = 'manual_fr.html', 'manual_en.html'
# chapter 4: the album bullet leaves the crossfade list, as a rule for everyone
edit(FR, '''  <li><strong>Les albums sans pause.</strong> Deux pistes qui se suivent dans un même album, quand la musique ne s'arrête pas entre elles (un concert, un disque mixé, un opéra), s'enchaînent sans fondu et sans blanc. Les pistes d'un CD audio s'enchaînent toujours ainsi.</li>
''', '')
edit(EN, '''  <li><strong>Albums without pauses.</strong> Two tracks that follow each other in the same album, when the music does not stop between them (a concert, a mixed record, an opera), are joined with no fade and no gap. The tracks of an audio CD are always joined that way.</li>
''', '')
edit(FR, '''<p>Pendant le fondu, la chanson qui monte est déjà la chanson en cours''', '''<p><strong>Les albums sans pause</strong>, fondu enchaîné allumé ou non : deux pistes qui se suivent dans un même album, quand la musique ne s'arrête pas entre elles (un concert, un disque mixé, un opéra), s'enchaînent sans le moindre blanc, et sans fondu. Les pistes d'un CD audio s'enchaînent toujours ainsi.</p>
<p>Pendant le fondu, la chanson qui monte est déjà la chanson en cours''')
edit(EN, '''<p>During the fade, the rising song is already the current song''', '''<p><strong>Albums without pauses</strong>, crossfade on or off: two tracks that follow each other in the same album, when the music does not stop between them (a concert, a mixed record, an opera), are joined without the slightest gap, and with no fade. The tracks of an audio CD are always joined that way.</p>
<p>During the fade, the rising song is already the current song''')
# chapter 15: CD tracks, and the new extraction option
edit(FR, '''Quand le fondu enchaîné est allumé (<kbd>F</kbd>), les pistes s'enchaînent sans blanc, et jamais avec un fondu, comme sur une platine.</p>''',
     '''Les pistes s'enchaînent sans blanc, et jamais avec un fondu enchaîné, comme sur une platine.</p>''')
edit(EN, '''When the crossfade is on (<kbd>F</kbd>), the tracks follow each other with no gap, and never with a fade, as on a CD player.</p>''',
     '''The tracks follow each other with no gap, and never with a crossfade, as on a CD player.</p>''')
edit(FR, '''  <li><strong>Vérifier avec AccurateRip</strong> et <strong>Écrire un journal</strong> : cochées par défaut ;</li>''',
     '''  <li><strong>Vérifier avec AccurateRip</strong> et <strong>Écrire un journal</strong> : cochées par défaut ;</li>
  <li><strong>Écrire le gain du volume dans les fichiers (ReplayGain)</strong>, cochée par défaut : MediaAccess mesure le volume de chaque piste pendant l'extraction et écrit dans les fichiers FLAC, MP3, Ogg Vorbis et Opus le gain de la piste et celui de l'album, que MediaAccess et les autres lecteurs utilisent pour jouer les chansons à un volume comparable (<a href="#audio">section 4</a>). Les fichiers d'un album sont alors écrits à la fin de l'extraction, une fois tout le disque lu. Rien n'est écrit dans un fichier WAV ;</li>''')
edit(EN, '''  <li><strong>Verify with AccurateRip</strong> and <strong>Write a log</strong>: checked by default;</li>''',
     '''  <li><strong>Verify with AccurateRip</strong> and <strong>Write a log</strong>: checked by default;</li>
  <li><strong>Write the volume gain into the files (ReplayGain)</strong>, checked by default: MediaAccess measures the volume of each track during the extraction and writes the track gain and the album gain into the FLAC, MP3, Ogg Vorbis and Opus files, which MediaAccess and other players use to play the songs at a comparable volume (<a href="#audio">section 4</a>). The files of an album are then written at the end of the extraction, once the whole disc is read. Nothing is written into a WAV file;</li>''')
# chapter 22: the album box only matters with the crossfade on
edit(FR, '''  <li><strong>Pas de fondu enchaîné entre les pistes d'un même album</strong> (activé par défaut) : les pistes d'un album sans pause s'enchaînent sans fondu et sans blanc.</li>''',
     '''  <li><strong>Pas de fondu enchaîné entre les pistes d'un même album</strong> (activé par défaut) : quand le fondu enchaîné est allumé, les pistes d'un album sans pause s'enchaînent quand même sans fondu et sans blanc ; décochée, elles se fondent l'une dans l'autre. Le fondu enchaîné éteint, elles s'enchaînent toujours sans blanc.</li>''')
edit(EN, '''  <li><strong>No crossfade between the tracks of the same album</strong> (on by default): the tracks of an album without pauses are joined with no fade and no gap.</li>''',
     '''  <li><strong>No crossfade between the tracks of the same album</strong> (on by default): with the crossfade on, the tracks of an album without pauses are still joined with no fade and no gap; unchecked, they fade into each other. With the crossfade off, they are always joined with no gap.</li>''')

# changelog
edit('changelog_fr.html', '''Le seuil du silence se règle. Deux pistes d'un même album dont la musique ne s'arrête pas entre elles (concert, disque mixé, opéra) s'enchaînent sans fondu et sans blanc ; les pistes d'un CD audio aussi.</p>''',
     '''Le seuil du silence se règle.</p>
<p>Nouveau, fondu enchaîné allumé ou non : deux pistes d'un même album dont la musique ne s'arrête pas entre elles (concert, disque mixé, opéra) s'enchaînent <strong>sans le moindre blanc</strong>, et sans fondu ; les pistes d'un CD audio aussi. Avant, un court silence les séparait.</p>''')
edit('changelog_en.html', '''The silence threshold can be set. Two tracks of the same album whose music does not stop between them (concert, mixed record, opera) are joined with no fade and no gap; so are the tracks of an audio CD.</p>''',
     '''The silence threshold can be set.</p>
<p>New, crossfade on or off: two tracks of the same album whose music does not stop between them (concert, mixed record, opera) are joined <strong>without the slightest gap</strong>, and with no fade; so are the tracks of an audio CD. Before, a short silence separated them.</p>''')
edit('changelog_fr.html', '''Un gain qui monte le volume ne sature jamais.</p>''',
     '''Un gain qui monte le volume ne sature jamais. L'extraction de CD écrit maintenant ce gain (piste et album) dans les fichiers FLAC, MP3, Ogg Vorbis et Opus qu'elle crée : la case « Écrire le gain du volume dans les fichiers (ReplayGain) » de ses options, cochée au départ.</p>''')
edit('changelog_en.html', '''A gain that raises the volume never clips.</p>''',
     '''A gain that raises the volume never clips. The CD extraction now writes this gain (track and album) into the FLAC, MP3, Ogg Vorbis and Opus files it makes: the "Write the volume gain into the files (ReplayGain)" box of its options, checked at first.</p>''')
print('ok')
