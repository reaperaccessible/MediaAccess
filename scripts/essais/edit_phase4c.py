import os
ROOT = r'C:\Claude\MediaAccess'


def edit(rel, old, new, count=1):
    path = os.path.join(ROOT, rel)
    b = open(path, 'rb').read().decode('utf-8')
    crlf = '\r\n' in b
    o = old.replace('\n', '\r\n') if crlf else old
    n = new.replace('\n', '\r\n') if crlf else new
    assert b.count(o) == count, (rel, b.count(o), old[:70])
    b = b.replace(o, n)
    open(path, 'wb').write(b.encode('utf-8'))


P = 'src/player.cpp'
edit(P, '''static std::atomic<bool>  s_xfCdJoined{false};  // the join happened; the UI has not caught up yet
''', '''static std::atomic<bool>  s_xfCdJoined{false};  // the join happened; the UI has not caught up yet
static HSYNC              s_xfGapSync = 0;      // continuous album: the join is set up 0.25 s before the end
static HSTREAM            s_xfGapSyncSong = 0;
''')
# the precise join, set up shortly before the end
edit(P, '''// Mixtime sync at the end of the music of the song going out: the rest is''', '''// Continuous album (phase 4), mixtime sync 0.25 s before the end of the song:
// the next song gets a start delay of exactly what is left of this one, in
// mixer samples, and is unpaused. BASSmix then starts it on the very sample
// after the last one of this song (an unpause in the END sync itself came
// 32 samples late: the end is only seen once a mixing block is done).
static void CALLBACK OnGaplessSetup(HSYNC, DWORD channel, DWORD, void*) {
    if (!s_xfGapArmed.load() || channel != s_xfGapSong.load() || !s_xfGapArmed.exchange(false)) return;
    DWORD next = s_xfNext.load();
    if (!next) return;
    QWORD pos = BASS_Mixer_ChannelGetPosition(channel, BASS_POS_BYTE);
    QWORD len = BASS_ChannelGetLength(channel, BASS_POS_BYTE);
    QWORD delay = 0;
    if (pos != (QWORD)-1 && len != (QWORD)-1 && len > pos)
        delay = BASS_ChannelSeconds2Bytes(s_mixer, BASS_ChannelBytes2Seconds(channel, len - pos));
    BASS_Mixer_ChannelSetPosition(next, delay, BASS_POS_MIXER_DELAY);
    BASS_Mixer_ChannelFlags(next, 0, BASS_MIXER_CHAN_PAUSE);
    s_xfFadingOut.store(channel);   // its END then only lets it go
    PostMessage(g_hwnd, WM_CROSSFADE_START, (WPARAM)next, (LPARAM)channel);
}

// Mixtime sync at the end of the music of the song going out: the rest is''')
edit(P, '''    s_xfGapArmed.store(false);
    s_xfCdArmed.store(false);''', '''    s_xfGapArmed.store(false);
    s_xfCdArmed.store(false);
    if (s_xfGapSync && s_xfGapSyncSong) BASS_Mixer_ChannelRemoveSync(s_xfGapSyncSong, s_xfGapSync);
    s_xfGapSync = 0;
    s_xfGapSyncSong = 0;''')
edit(P, '''        s_xfGapSong.store(s_song);
        s_xfGapArmed.store(true);''', '''        s_xfGapSong.store(s_song);
        s_xfGapArmed.store(true);
        // The precise join, set up 0.25 s before the end; if the mixer is
        // already past that point, the END sync joins (32 samples late).
        QWORD lenB = BASS_ChannelGetLength(s_song, BASS_POS_BYTE);
        QWORD setupB = BASS_ChannelSeconds2Bytes(s_song, lenCur - 0.25);
        if (lenB != (QWORD)-1 && lenCur > 0.5 && decodedNow(s_song) < lenCur - 0.3) {
            s_xfGapSync = BASS_Mixer_ChannelSetSync(s_song, BASS_SYNC_POS | BASS_SYNC_MIXTIME | BASS_SYNC_ONETIME,
                                                   setupB, OnGaplessSetup, nullptr);
            s_xfGapSyncSong = s_xfGapSync ? s_song : 0;
        }''')
edit(P, '''    bool gapless = false;
    if (g_crossfadeAlbumGapless) {''', '''    auto decodedNow = [](HSTREAM s) { return SongDecodePos(s); };
    bool gapless = false;
    if (g_crossfadeAlbumGapless) {''')
# the switch must also forget the gapless sync of the song going out
edit(P, '''        s_xfEndSync = 0;       // belongs to the song going out now
        s_xfEndSyncSong = 0;
        s_xfEndByte = 0;''', '''        s_xfEndSync = 0;       // belongs to the song going out now
        s_xfEndSyncSong = 0;
        s_xfEndByte = 0;
        s_xfGapSync = 0;
        s_xfGapSyncSong = 0;''')
print('ok')
