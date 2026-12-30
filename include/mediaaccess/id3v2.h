#pragma once
// id3v2.h — v2.82 (Jack): one bounds-checked reader for ID3v2.2, 2.3 and 2.4
// tag blocks. Pure: no BASS, no UI. Every function takes the tag block and the
// number of bytes really available at that address; nothing is ever read past
// it, whatever the sizes written inside the tag say.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace mediaaccess {
namespace id3 {

struct Frame {
    char id[5];            // 4-letter id; v2.2 ids are mapped (TT2 -> TIT2...),
                           // unmapped v2.2 ids keep their 3 letters
    const uint8_t* data;   // valid only during the callback
    size_t size;
    bool resynced;         // data was unsynchronised and has been restored
};

// 2, 3 or 4 for a usable tag header, 0 otherwise.
int Version(const uint8_t* tag, size_t avail);

// Bytes the header says the tag takes (10 + size), 0 if it is not a tag.
size_t DeclaredLength(const uint8_t* tag, size_t avail);

// Walks the frames; fn returns false to stop. False if the tag is unusable.
bool ForEachFrame(const uint8_t* tag, size_t avail, const std::function<bool(const Frame&)>& fn);

// Walks the sub-frames inside a frame body (CHAP, CTOC), same rules as the
// tag's own frames. `alreadyResynced`: the parent frame was resynchronised.
bool ForEachSubFrame(int version, const uint8_t* data, size_t size, bool alreadyResynced,
                     const std::function<bool(const Frame&)>& fn);

// Text of the first frame with this id (T***), in UTF-8; "" if none.
std::string Text(const uint8_t* tag, size_t avail, const char* id4);

// TXXX value whose description matches (case ignored), in UTF-8.
std::string UserText(const uint8_t* tag, size_t avail, const char* desc);

// COMM text: the one with an empty description first, else the first whose
// description does not start with "iTun"; "" if none.
std::string Comment(const uint8_t* tag, size_t avail);

// CHAP frames: start time in ms and the title of the TIT2 sub-frame (UTF-8,
// "" if none), in tag order.
struct ChapterEntry { uint32_t startMs; std::string title; };
std::vector<ChapterEntry> Chapters(const uint8_t* tag, size_t avail);

// Decodes a text-frame body (encoding byte + text) to UTF-8, up to the first
// terminator.
std::string DecodeTextBody(const uint8_t* data, size_t size);

} // namespace id3
} // namespace mediaaccess
