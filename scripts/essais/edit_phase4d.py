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
edit(P, '''static HSYNC              s_xfGapSync = 0;      // continuous album: the join is set up 0.25 s before the end
''', '''static HSYNC              s_xfGapSync = 0;      // continuous album: the join is set up 0.25 s before the end
static std::atomic<bool>  s_xfNextDetached{false};  // next song kept out of the mixer until the join
static DWORD              s_xfNextAddFlags = 0;     // its mixer flags (without PAUSE)
''')
edit(P, '''    QWORD delay = 0;
    if (pos != (QWORD)-1 && len != (QWORD)-1 && len > pos)
        delay = BASS_ChannelSeconds2Bytes(s_mixer, BASS_ChannelBytes2Seconds(channel, len - pos));
    // Back to its first sample, with nothing kept from an earlier read.
    BASS_Mixer_ChannelSetPosition(next, 0, BASS_POS_BYTE | BASS_POS_MIXER_RESET);
    BASS_Mixer_ChannelSetPosition(next, delay, BASS_POS_MIXER_DELAY);
    BASS_Mixer_ChannelFlags(next, 0, BASS_MIXER_CHAN_PAUSE);''', '''    QWORD delay = 0;
    if (pos != (QWORD)-1 && len != (QWORD)-1 && len > pos)
        delay = BASS_ChannelSeconds2Bytes(s_mixer, BASS_ChannelBytes2Seconds(channel, len - pos));
    // The next song joins the mixer only now, starting `delay` mixer bytes
    // from here: a source that waited PAUSED in the mixer lost its first 16
    // samples when unpaused (measured), which a join without a gap hears.
    if (s_xfNextDetached.exchange(false)) {
        BASS_Mixer_StreamAddChannelEx(s_mixer, next, s_xfNextAddFlags, delay, 0);
    } else {
        BASS_Mixer_ChannelSetPosition(next, delay, BASS_POS_MIXER_DELAY);
        BASS_Mixer_ChannelFlags(next, 0, BASS_MIXER_CHAN_PAUSE);
    }''')
edit(P, '''        const DWORD flags = BASS_MIXER_CHAN_PAUSE | BASS_MIXER_CHAN_NORAMPIN |
                            (info.chans > 2 ? BASS_MIXER_CHAN_DOWNMIX : 0);''', '''        s_xfNextAddFlags = BASS_MIXER_CHAN_NORAMPIN | (info.chans > 2 ? BASS_MIXER_CHAN_DOWNMIX : 0);
        s_xfNextDetached.store(false);
        const DWORD flags = BASS_MIXER_CHAN_PAUSE | s_xfNextAddFlags;''')
edit(P, '''        OutputLock lock(g_fxStream);
        CrossfadeRemoveSync();
        if (s_xfNextStartSec != 0.0) {
            BASS_Mixer_ChannelSetPosition(s_xfNext.load(), 0, BASS_POS_BYTE | BASS_POS_MIXER_RESET);
            s_xfNextStartSec = 0.0;
        }''', '''        OutputLock lock(g_fxStream);
        CrossfadeRemoveSync();
        // Out of the mixer until the join, at its first sample.
        if (!s_xfNextDetached.load()) {
            BASS_Mixer_ChannelRemove(s_xfNext.load());
            BASS_ChannelSetPosition(s_xfNext.load(), 0, BASS_POS_BYTE);
            s_xfNextDetached.store(true);
        }
        s_xfNextStartSec = 0.0;''')
# leaving the gapless plan: back into the mixer, paused
edit(P, '''    if (s_xfGapArmed.load()) { OutputLock lock(g_fxStream); CrossfadeRemoveSync(); }''', '''    if (s_xfGapArmed.load() || s_xfNextDetached.load()) {
        OutputLock lock(g_fxStream);
        CrossfadeRemoveSync();
        if (s_xfNextDetached.exchange(false)) {
            BASS_Mixer_StreamAddChannel(s_mixer, s_xfNext.load(), s_xfNextAddFlags | BASS_MIXER_CHAN_PAUSE);
            s_xfNextStartSec = -1.0;   // placed again below
        }
    }''')
# the END fallback join must also plug a detached next in
edit(P, '''        DWORD next = s_xfNext.load();
        if (next) {
            BASS_Mixer_ChannelFlags(next, 0, BASS_MIXER_CHAN_PAUSE);
            s_xfFadingOut.store(channel);''', '''        DWORD next = s_xfNext.load();
        if (next) {
            if (s_xfNextDetached.exchange(false))
                BASS_Mixer_StreamAddChannel(s_mixer, next, s_xfNextAddFlags);
            else
                BASS_Mixer_ChannelFlags(next, 0, BASS_MIXER_CHAN_PAUSE);
            s_xfFadingOut.store(channel);''')
print('ok')
