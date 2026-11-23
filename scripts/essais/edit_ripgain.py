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


# ---------------- loudness: a meter fed in pieces
edit('include/mediaaccess/loudness.h', '''// Whole-file measure on the calling thread (a worker). `cancel` may be null.''', '''// The same measure fed in pieces (CD extraction: the PCM as it is read).
class LoudnessMeter {
public:
    void Begin(unsigned freq, int chans);
    void Add(const float* interleaved, size_t frames);
    // false: nothing above the gates (silence) or nothing fed.
    bool Result(double& lufs, double& peak, double& seconds) const;
private:
    struct Biquad { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0; };
    unsigned m_freq = 0;
    int m_chans = 0;
    std::vector<Biquad> m_shelf, m_hp;
    std::vector<double> m_weight, m_sub;
    double m_acc = 0.0, m_peak = 0.0;
    size_t m_accFrames = 0, m_frames = 0;
};

// Whole-file measure on the calling thread (a worker). `cancel` may be null.''')

L = 'src/loudness.cpp'
edit(L, '''LoudnessInfo MeasureLoudness(const std::wstring& path, const volatile bool* cancel) {
    LoudnessInfo out;
    HSTREAM h = BASS_StreamCreateFile(FALSE, path.c_str(), 0, 0,
                                      BASS_UNICODE | BASS_STREAM_DECODE | BASS_SAMPLE_FLOAT);
    if (!h) return out;
    BASS_CHANNELINFO ci = {};
    BASS_ChannelGetInfo(h, &ci);
    if (!ci.freq || !ci.chans) { BASS_StreamFree(h); return out; }
    out.album = StreamAlbumTag(h);
    const int ch = static_cast<int>(ci.chans);
    // BS.1770 channel weights: L, R, C = 1, LFE = 0, surrounds = 1.41. A mono
    // file is heard on both speakers: counted twice.
    std::vector<double> weight(ch, 1.0);
    if (ch == 1) weight[0] = 2.0;
    if (ch >= 6) { weight[3] = 0.0; weight[4] = 1.41; weight[5] = 1.41; }
    std::vector<Biquad> shelf(ch), hp(ch);
    for (int c = 0; c < ch; ++c) KWeighting(ci.freq, shelf[c], hp[c]);

    const size_t subFrames = ci.freq / 10;            // 100 ms
    std::vector<double> subEnergy;                     // weighted mean square per 100 ms
    std::vector<float> buf(4096 * ch);
    double acc = 0.0, peak = 0.0;
    size_t accFrames = 0, totalFrames = 0;
    for (;;) {
        if (cancel && *cancel) { BASS_StreamFree(h); return out; }
        DWORD got = BASS_ChannelGetData(h, buf.data(), static_cast<DWORD>(buf.size() * sizeof(float)) | BASS_DATA_FLOAT);
        if (got == (DWORD)-1 || got == 0) break;
        size_t frames = got / sizeof(float) / ch;
        for (size_t f = 0; f < frames; ++f) {
            double e = 0.0;
            for (int c = 0; c < ch; ++c) {
                double x = buf[f * ch + c];
                double ax = fabs(x);
                if (ax > peak) peak = ax;
                double y = hp[c].Run(shelf[c].Run(x));
                e += weight[c] * y * y;
            }
            acc += e;
            if (++accFrames == subFrames) {
                subEnergy.push_back(acc / subFrames);
                acc = 0.0;
                accFrames = 0;
            }
        }
        totalFrames += frames;
    }
    BASS_StreamFree(h);
    out.seconds = static_cast<double>(totalFrames) / ci.freq;
    out.peak = peak;
    // 400 ms blocks every 100 ms, then the two gates.
    std::vector<double> blocks;
    for (size_t i = 0; i + 4 <= subEnergy.size(); ++i)
        blocks.push_back((subEnergy[i] + subEnergy[i + 1] + subEnergy[i + 2] + subEnergy[i + 3]) / 4.0);
    auto lufsOf = [](double e) { return -0.691 + 10.0 * log10(e > 1e-20 ? e : 1e-20); };
    double sum = 0.0;
    size_t n = 0;
    for (double b : blocks) if (lufsOf(b) > -70.0) { sum += b; ++n; }
    if (!n) return out;                                // silence: nothing to say
    double relGate = lufsOf(sum / n) - 10.0;
    sum = 0.0; n = 0;
    for (double b : blocks) if (lufsOf(b) > -70.0 && lufsOf(b) > relGate) { sum += b; ++n; }
    if (!n) return out;
    out.lufs = lufsOf(sum / n);
    out.ok = true;
    return out;
}''', '''void LoudnessMeter::Begin(unsigned freq, int chans) {
    m_freq = freq;
    m_chans = chans;
    // BS.1770 channel weights: L, R, C = 1, LFE = 0, surrounds = 1.41. A mono
    // file is heard on both speakers: counted twice.
    m_weight.assign(chans, 1.0);
    if (chans == 1) m_weight[0] = 2.0;
    if (chans >= 6) { m_weight[3] = 0.0; m_weight[4] = 1.41; m_weight[5] = 1.41; }
    m_shelf.assign(chans, Biquad());
    m_hp.assign(chans, Biquad());
    for (int c = 0; c < chans; ++c) {
        mediaaccess::Biquad s, h;
        KWeighting(freq, s, h);
        m_shelf[c] = { s.b0, s.b1, s.b2, s.a1, s.a2 };
        m_hp[c] = { h.b0, h.b1, h.b2, h.a1, h.a2 };
    }
    m_sub.clear();
    m_acc = m_peak = 0.0;
    m_accFrames = m_frames = 0;
}

void LoudnessMeter::Add(const float* x, size_t frames) {
    if (!m_chans || !m_freq) return;
    const size_t subFrames = m_freq / 10;   // 100 ms
    auto run = [](Biquad& q, double v) {
        double y = q.b0 * v + q.b1 * q.x1 + q.b2 * q.x2 - q.a1 * q.y1 - q.a2 * q.y2;
        q.x2 = q.x1; q.x1 = v; q.y2 = q.y1; q.y1 = y;
        return y;
    };
    for (size_t f = 0; f < frames; ++f) {
        double e = 0.0;
        for (int c = 0; c < m_chans; ++c) {
            double v = x[f * m_chans + c];
            double av = fabs(v);
            if (av > m_peak) m_peak = av;
            double y = run(m_hp[c], run(m_shelf[c], v));
            e += m_weight[c] * y * y;
        }
        m_acc += e;
        if (++m_accFrames == subFrames) {
            m_sub.push_back(m_acc / subFrames);
            m_acc = 0.0;
            m_accFrames = 0;
        }
    }
    m_frames += frames;
}

bool LoudnessMeter::Result(double& lufs, double& peak, double& seconds) const {
    seconds = m_freq ? static_cast<double>(m_frames) / m_freq : 0.0;
    peak = m_peak;
    // 400 ms blocks every 100 ms, then the two gates.
    std::vector<double> blocks;
    for (size_t i = 0; i + 4 <= m_sub.size(); ++i)
        blocks.push_back((m_sub[i] + m_sub[i + 1] + m_sub[i + 2] + m_sub[i + 3]) / 4.0);
    auto lufsOf = [](double e) { return -0.691 + 10.0 * log10(e > 1e-20 ? e : 1e-20); };
    double sum = 0.0;
    size_t n = 0;
    for (double b : blocks) if (lufsOf(b) > -70.0) { sum += b; ++n; }
    if (!n) return false;                              // silence: nothing to say
    double relGate = lufsOf(sum / n) - 10.0;
    sum = 0.0; n = 0;
    for (double b : blocks) if (lufsOf(b) > -70.0 && lufsOf(b) > relGate) { sum += b; ++n; }
    if (!n) return false;
    lufs = lufsOf(sum / n);
    return true;
}

LoudnessInfo MeasureLoudness(const std::wstring& path, const volatile bool* cancel) {
    LoudnessInfo out;
    HSTREAM h = BASS_StreamCreateFile(FALSE, path.c_str(), 0, 0,
                                      BASS_UNICODE | BASS_STREAM_DECODE | BASS_SAMPLE_FLOAT);
    if (!h) return out;
    BASS_CHANNELINFO ci = {};
    BASS_ChannelGetInfo(h, &ci);
    if (!ci.freq || !ci.chans) { BASS_StreamFree(h); return out; }
    out.album = StreamAlbumTag(h);
    const int ch = static_cast<int>(ci.chans);
    LoudnessMeter meter;
    meter.Begin(ci.freq, ch);
    std::vector<float> buf(4096 * ch);
    for (;;) {
        if (cancel && *cancel) { BASS_StreamFree(h); return out; }
        DWORD got = BASS_ChannelGetData(h, buf.data(), static_cast<DWORD>(buf.size() * sizeof(float)) | BASS_DATA_FLOAT);
        if (got == (DWORD)-1 || got == 0) break;
        meter.Add(buf.data(), got / sizeof(float) / ch);
    }
    BASS_StreamFree(h);
    out.ok = meter.Result(out.lufs, out.peak, out.seconds);
    return out;
}''')
# the anonymous Biquad of loudness.cpp is reachable as mediaaccess::Biquad? it is in an
# anonymous namespace inside mediaaccess: unqualified works from mediaaccess scope.
edit(L, '''        mediaaccess::Biquad s, h;''', '''        ::mediaaccess::Biquad s, h;''')

# ---------------- cd_ripper: job flag, deferred encoding
edit('include/mediaaccess/cd_ripper.h', '''    bool writeLog = true;''', '''    bool writeLog = true;
    // ReplayGain (R128 for Opus) written into the files (not WAV): each track
    // is first kept as PCM in a temporary file while its volume is measured;
    // once the album is read, the tracks are encoded with their track and
    // album gains (the album gain needs every track).
    bool writeGain = true;''')

R = 'src/cd_ripper.cpp'
edit(R, '#include "bassenc_ogg.h"\n', '#include "bassenc_ogg.h"\n#include "loudness.h"\n#include <cmath>\n')
edit(R, '''std::wstring BuildOptions(const RipJob& job, const RipTrack& t, const std::wstring& coverPath) {''', '''// Volume gains of a track (ReplayGain 2.0: reference -18 LUFS).
struct GainTags {
    bool   has = false;
    double trackLufs = 0, trackPeak = 0, albumLufs = 0, albumPeak = 0;
};

std::wstring Num(const wchar_t* fmt, double v) {
    wchar_t b[64];
    _snwprintf_s(b, _countof(b), _TRUNCATE, fmt, v);
    std::wstring s = b;
    for (wchar_t& c : s) if (c == L',') c = L'.';   // always a dot, whatever the locale
    return s;
}

std::wstring BuildOptions(const RipJob& job, const RipTrack& t, const std::wstring& coverPath,
                          const GainTags& g = GainTags()) {''')
edit(R, '''            add(L"--picture", coverPath);
            break;
        case RipFormat::MP3:''', '''            if (g.has) {
                add(L"-T", L"REPLAYGAIN_TRACK_GAIN=" + Num(L"%.2f dB", -18.0 - g.trackLufs));
                add(L"-T", L"REPLAYGAIN_TRACK_PEAK=" + Num(L"%.6f", g.trackPeak));
                add(L"-T", L"REPLAYGAIN_ALBUM_GAIN=" + Num(L"%.2f dB", -18.0 - g.albumLufs));
                add(L"-T", L"REPLAYGAIN_ALBUM_PEAK=" + Num(L"%.6f", g.albumPeak));
            }
            add(L"--picture", coverPath);
            break;
        case RipFormat::MP3:''')
edit(R, '''            add(L"--ti", coverPath);
            break;''', '''            if (g.has) {
                add(L"--tv", L"TXXX=REPLAYGAIN_TRACK_GAIN=" + Num(L"%.2f dB", -18.0 - g.trackLufs));
                add(L"--tv", L"TXXX=REPLAYGAIN_TRACK_PEAK=" + Num(L"%.6f", g.trackPeak));
                add(L"--tv", L"TXXX=REPLAYGAIN_ALBUM_GAIN=" + Num(L"%.2f dB", -18.0 - g.albumLufs));
                add(L"--tv", L"TXXX=REPLAYGAIN_ALBUM_PEAK=" + Num(L"%.6f", g.albumPeak));
            }
            add(L"--ti", coverPath);
            break;''')
edit(R, '''            if (!t.recordingMbid.empty()) add(L"-c", L"MUSICBRAINZ_TRACKID=" + t.recordingMbid);
            add(L"--picture", coverPath);''', '''            if (!t.recordingMbid.empty()) add(L"-c", L"MUSICBRAINZ_TRACKID=" + t.recordingMbid);
            if (g.has) {
                add(L"-c", L"REPLAYGAIN_TRACK_GAIN=" + Num(L"%.2f dB", -18.0 - g.trackLufs));
                add(L"-c", L"REPLAYGAIN_TRACK_PEAK=" + Num(L"%.6f", g.trackPeak));
                add(L"-c", L"REPLAYGAIN_ALBUM_GAIN=" + Num(L"%.2f dB", -18.0 - g.albumLufs));
                add(L"-c", L"REPLAYGAIN_ALBUM_PEAK=" + Num(L"%.6f", g.albumPeak));
            }
            add(L"--picture", coverPath);''')
edit(R, '''            if (!t.recordingMbid.empty()) add(L"--comment", L"MUSICBRAINZ_TRACKID=" + t.recordingMbid);
            add(L"--picture", coverPath);''', '''            if (!t.recordingMbid.empty()) add(L"--comment", L"MUSICBRAINZ_TRACKID=" + t.recordingMbid);
            if (g.has) {
                // Opus: R128 gains, Q7.8 dB relative to -23 LUFS (RFC 7845).
                auto q78 = [](double lufs) { return std::to_wstring(static_cast<int>(lround((-23.0 - lufs) * 256.0))); };
                add(L"--comment", L"R128_TRACK_GAIN=" + q78(g.trackLufs));
                add(L"--comment", L"R128_ALBUM_GAIN=" + q78(g.albumLufs));
            }
            add(L"--picture", coverPath);''')
edit(R, '''HENCODE StartEncoder(HSTREAM s, const RipJob& job, const RipTrack& t,
                     const std::wstring& path, const std::wstring& coverPath) {
    const DWORD flags = BASS_ENCODE_AUTOFREE | BASS_UNICODE;
    if (job.format == RipFormat::WAV) return BASS_Encode_StartPCMFile(s, flags, path.c_str());
    std::wstring opts = BuildOptions(job, t, coverPath);''', '''HENCODE StartEncoder(HSTREAM s, const RipJob& job, const RipTrack& t,
                     const std::wstring& path, const std::wstring& coverPath,
                     const GainTags& gain = GainTags()) {
    const DWORD flags = BASS_ENCODE_AUTOFREE | BASS_UNICODE;
    if (job.format == RipFormat::WAV) return BASS_Encode_StartPCMFile(s, flags, path.c_str());
    std::wstring opts = BuildOptions(job, t, coverPath, gain);''')
edit(R, '''    ArTrackResult arResult;
    bool     written = false;
};''', '''    ArTrackResult arResult;
    bool     written = false;
    // Gain written (job.writeGain): the PCM waits in pcmTemp until the album
    // is read; its loudness was measured on the way.
    std::wstring pcmTemp;
    bool     measured = false;
    double   lufs = 0, peak = 0, seconds = 0;
};

bool Deferred(const RipJob& job) { return job.writeGain && job.format != RipFormat::WAV; }''')
# RipOneTrack: write PCM to a temp file instead of the encoder
edit(R, '''    if (!StartEncoder(source, job, t, partPath, coverPath)) {
        int err = BASS_ErrorGetCode();''', '''    const bool deferred = Deferred(job);
    HANDLE pcmFile = INVALID_HANDLE_VALUE;
    mediaaccess::LoudnessMeter meter;
    std::vector<float> fbuf;
    const std::wstring pcmPath = finalPath + L".pcm.part";
    if (deferred) {
        pcmFile = CreateFileW(pcmPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_TEMPORARY, nullptr);
        if (pcmFile == INVALID_HANDLE_VALUE) {
            LogF("CDRIP", "cannot create %ls: %lu", pcmPath.c_str(), GetLastError());
            BASS_StreamFree(source);
            PostError(notify, Fmt(T("Cannot write to the folder %ls. Choose another folder."), job.folder));
            return TrackResult::Failed;
        }
        meter.Begin(44100, 2);
    } else if (!StartEncoder(source, job, t, partPath, coverPath)) {
        int err = BASS_ErrorGetCode();''')
edit(R, '''        // The encoder stops by itself when it cannot write (disk full...).
        if (!BASS_Encode_IsActive(source)) {''', '''        if (deferred) {
            DWORD wrote = 0;
            if (!WriteFile(pcmFile, buf, got, &wrote, nullptr) || wrote != got) {
                LogF("CDRIP", "write failed %ls: %lu", pcmPath.c_str(), GetLastError());
                PostError(notify, Fmt(T("Writing to %ls failed. The disk may be full."), job.folder));
                result = TrackResult::Failed;
                break;
            }
            const short* pcm16 = reinterpret_cast<const short*>(buf);
            fbuf.resize(got / 2);
            for (size_t k = 0; k < fbuf.size(); ++k) fbuf[k] = pcm16[k] / 32768.0f;
            meter.Add(fbuf.data(), fbuf.size() / 2);
        }
        // The encoder stops by itself when it cannot write (disk full...).
        if (!deferred && !BASS_Encode_IsActive(source)) {''')
edit(R, '''    BASS_Encode_Stop(source);   // flushes and closes the file
    BASS_StreamFree(source);
    if (result != TrackResult::Done) {
        DeleteFileW(partPath.c_str());
        return result;
    }''', '''    if (deferred) {
        CloseHandle(pcmFile);
        BASS_StreamFree(source);
        if (result != TrackResult::Done) {
            DeleteFileW(pcmPath.c_str());
            return result;
        }
        out.crcCopy = crc;
        out.ar = acc.Result();
        out.pcmTemp = pcmPath;
        out.measured = meter.Result(out.lufs, out.peak, out.seconds);
        LogF("CDRIP", "track %d read, %.2f LUFS, peak %.4f", t.index, out.lufs, out.peak);
        return TrackResult::Done;   // encoded once the album is read
    }
    BASS_Encode_Stop(source);   // flushes and closes the file
    BASS_StreamFree(source);
    if (result != TrackResult::Done) {
        DeleteFileW(partPath.c_str());
        return result;
    }''')
# the second pass: encode with the gains
edit(R, '''void Worker(RipJob job, HWND notify) {''', '''// Second pass (job.writeGain): a track kept as PCM is encoded with its gains,
// through a push stream, as the Secure mode does. False on a failure (said).
bool EncodeDeferred(const RipJob& job, const RipTrack& t, TrackOutcome& out,
                    const std::wstring& coverPath, const GainTags& gain, HWND notify) {
    std::wstring finalPath = job.folder + L"\\\\" + t.fileName + RipFormatExtension(job.format);
    std::wstring partPath = finalPath + L".part";
    HANDLE f = CreateFileW(out.pcmTemp.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                           FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    HSTREAM source = (f != INVALID_HANDLE_VALUE)
        ? BASS_StreamCreate(44100, 2, BASS_STREAM_DECODE, STREAMPROC_PUSH, nullptr) : 0;
    bool ok = source && StartEncoder(source, job, t, partPath, coverPath, gain);
    static BYTE buf[588 * 4 * 75];
    while (ok) {
        DWORD read = 0;
        if (!ReadFile(f, buf, sizeof(buf), &read, nullptr)) { ok = false; break; }
        if (read) BASS_StreamPutData(source, buf, read);
        else BASS_StreamPutData(source, nullptr, BASS_STREAMPROC_END);
        for (;;) {   // pull what was pushed through the encoder
            DWORD got = BASS_ChannelGetData(source, buf, sizeof(buf));
            if (got == static_cast<DWORD>(-1) || got == 0) break;
        }
        if (!BASS_Encode_IsActive(source)) { ok = false; break; }
        if (!read) break;
    }
    if (source) {
        BASS_Encode_Stop(source);
        BASS_StreamFree(source);
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    DeleteFileW(out.pcmTemp.c_str());
    out.pcmTemp.clear();
    if (ok && !MoveFileExW(partPath.c_str(), finalPath.c_str(), MOVEFILE_REPLACE_EXISTING)) ok = false;
    if (!ok) {
        LogF("CDRIP", "encoding failed for %ls: error %d", partPath.c_str(), BASS_ErrorGetCode());
        DeleteFileW(partPath.c_str());
        PostError(notify, Fmt(T("Writing to %ls failed. The disk may be full."), job.folder));
        return false;
    }
    out.written = true;
    LogF("CDRIP", "track %d written: %ls", t.index, finalPath.c_str());
    return true;
}

void Worker(RipJob job, HWND notify) {''')
edit(R, '''        cd->SetOffset(job.drive.bassIndex, 0);
        BASS_SetConfig(BASS_CONFIG_CD_SKIPERROR, TRUE);
        BASS_SetConfig(BASS_CONFIG_CD_RETRY, 2);
        cd->Release(job.drive.bassIndex);''', '''        cd->SetOffset(job.drive.bassIndex, 0);
        BASS_SetConfig(BASS_CONFIG_CD_SKIPERROR, TRUE);
        BASS_SetConfig(BASS_CONFIG_CD_RETRY, 2);
        cd->Release(job.drive.bassIndex);
        if (Deferred(job)) {
            // The album gain: energy average of the tracks read, by duration;
            // its peak: the highest. Then each track is encoded with its gains
            // (also the tracks read before a stop: they are kept, as always).
            double energy = 0, seconds = 0, albumPeak = 0;
            for (size_t i = 0; i < outcomes.size(); ++i) {
                const TrackOutcome& o = outcomes[i];
                if (o.pcmTemp.empty() || !o.measured || o.seconds <= 0) continue;
                energy += o.seconds * pow(10.0, o.lufs / 10.0);
                seconds += o.seconds;
                albumPeak = (std::max)(albumPeak, o.peak);
            }
            const double albumLufs = seconds > 0 ? 10.0 * log10(energy / seconds) : 0.0;
            std::vector<const RipTrack*> encoded;
            for (size_t i = 0; i < job.tracks.size(); ++i) {
                TrackOutcome& o = outcomes[i];
                if (o.pcmTemp.empty()) continue;
                GainTags g;
                g.has = o.measured && seconds > 0;
                g.trackLufs = o.lufs;
                g.trackPeak = o.peak;
                g.albumLufs = albumLufs;
                g.albumPeak = albumPeak;
                if (EncodeDeferred(job, job.tracks[i], o, tempCover, g, notify)) {
                    encoded.push_back(&job.tracks[i]);
                } else {
                    stopped = true;
                    for (size_t k = i + 1; k < outcomes.size(); ++k) {   // nothing half done is left
                        if (!outcomes[k].pcmTemp.empty()) DeleteFileW(outcomes[k].pcmTemp.c_str());
                        outcomes[k].pcmTemp.clear();
                    }
                    break;
                }
            }
            written = encoded;
            LogF("CDRIP", "album gain %.2f dB over %.0f s", -18.0 - albumLufs, seconds);
        }''')
print('ok')
