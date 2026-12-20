#ifndef OGG_DEMUXER_H_
#define OGG_DEMUXER_H_

#include <functional>
#include <cstdint>
#include <cstring>
#include <vector>

class OggDemuxer {
private:
    enum ParseState : int8_t {
        FIND_PAGE,
        PARSE_HEADER,
        PARSE_SEGMENTS,
        PARSE_DATA
    };

    struct Opus_t {
        bool    head_seen{false};
        bool    tags_seen{false};
        int     sample_rate{48000};
    };


    // Fixed-size buffers avoid dynamic allocation
    struct context_t {
        bool packet_continued{false};   // whether the current packet spans several segments
        uint8_t header[27];             // Ogg page header
        uint8_t seg_table[255];         // segment table of the current page
        uint8_t packet_buf[8192];       // 8 KB packet buffer
        size_t packet_len = 0;          // bytes collected in the buffer
        size_t seg_count = 0;           // segments in the current page
        size_t seg_index = 0;           // index of the segment being handled
        size_t data_offset = 0;         // bytes read in the current parsing step
        size_t bytes_needed = 0;        // bytes still needed for the current field
        size_t seg_remaining = 0;       // bytes left in the current segment
        size_t body_size = 0;           // total body size
        size_t body_offset = 0;         // body bytes read
    };
    
public:
    OggDemuxer() {
        Reset();
    }
    
    void Reset();
    
    size_t Process(const uint8_t* data, size_t size);

    /// @brief Set the callback called when a packet is ready
    /// @param on_demuxer_finished 
    void OnDemuxerFinished(std::function<void(const uint8_t* data, int sample_rate, size_t len)> on_demuxer_finished) {
        on_demuxer_finished_ = on_demuxer_finished;
    }
private:

    ParseState  state_ = ParseState::FIND_PAGE;
    context_t   ctx_;
    Opus_t      opus_info_;
    std::function<void(const uint8_t*, int, size_t)> on_demuxer_finished_;
};

#endif