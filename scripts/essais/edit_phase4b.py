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
edit(P, '''static std::atomic<int>   s_xfCdTrack{-1};      // zero-based track for BASS_CD_StreamSetTrack
''', '''static std::atomic<int>   s_xfCdTrack{-1};      // zero-based track for BASS_CD_StreamSetTrack
static std::atomic<bool>  s_xfCdJoined{false};  // the join happened; the UI has not caught up yet
''')
edit(P, '''        if (cd && track >= 0 && cd->StreamSetTrack(channel, static_cast<DWORD>(track))) {
            PostMessage(g_hwnd, WM_CROSSFADE_CD_JOIN, static_cast<WPARAM>(channel), 0);''', '''        if (cd && track >= 0 && cd->StreamSetTrack(channel, static_cast<DWORD>(track))) {
            s_xfCdJoined.store(true);
            PostMessage(g_hwnd, WM_CROSSFADE_CD_JOIN, static_cast<WPARAM>(channel), 0);''')
edit(P, '''    if (s_song && mediaaccess::IsCdaFile(g_currentSourcePath.c_str())) {
        if (s_xfNext.load()) CrossfadeFreeNext();''', '''    if (s_song && mediaaccess::IsCdaFile(g_currentSourcePath.c_str())) {
        if (s_xfCdJoined.load()) return;   // the UI moves to the next track first
        if (s_xfNext.load()) CrossfadeFreeNext();''')
edit(P, '''void HandleCrossfadeCdJoin(WPARAM stream) {
    if (!s_mixerChain || !g_fxStream || static_cast<HSTREAM>(stream) != s_song) return;''', '''void HandleCrossfadeCdJoin(WPARAM stream) {
    s_xfCdJoined.store(false);
    if (!s_mixerChain || !g_fxStream || static_cast<HSTREAM>(stream) != s_song) return;''')
# a new song loaded: no join pending any more
edit(P, '''static void CrossfadeDropAll() {
    CrossfadeFreeNext();''', '''static void CrossfadeDropAll() {
    s_xfCdJoined.store(false);
    CrossfadeFreeNext();''')
print('ok')
