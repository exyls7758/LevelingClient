// Optional GPU check against the actual Leveling NVDEC DLL, using an
// EncodeClip stream and a CSV of access-unit lengths/key flags from ffprobe.
#include "../../src/Leveling/Multiverse.Core/MultiverseCore.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using Pixels = std::vector<uint8_t>;
static void Require(bool valid, const char* message)
{
    if (!valid) throw std::runtime_error(message);
}

static void Replay(bool hevc, const char* clip, const char* csv, bool interrupt,
                   std::vector<Pixels>& reference)
{
    std::ifstream input(clip, std::ios::binary), packets(csv);
    void* raw = nullptr;
    const auto open = hevc ? MV_DecoderCreateHevc : MV_DecoderCreate;
    Require(open(1868, 1080, 480, &raw) >= 0 && raw, "decoder open");
    std::unique_ptr<void, decltype(&MV_DecoderDestroy)> decoder(raw, MV_DecoderDestroy);
    uint32_t size = 0, frame = 0, skipped = 0, resume = 0;
    bool waiting = false;
    size_t samples = 0;
    std::string flags;
    MV_DecoderStats stats{};
    while (packets >> size && packets.get() == ',' && packets >> flags)
    {
        Require(size && size <= 8 * 1024 * 1024, "invalid packet size");
        Pixels data(size);
        Require(bool(input.read(reinterpret_cast<char*>(data.data()), size)), "truncated clip");
        const bool key = flags.front() == 'K';
        ++frame;
        if (frame == 60 && interrupt)
        {
            Require(MV_DecoderSignalDiscontinuity(raw) >= 0, "signal discontinuity");
            waiting = true;
        }
        if (frame > 60 && key && !resume) resume = frame;
        if (waiting && !resume) { ++skipped; continue; }

        // The preview path is throttled to 4 Hz. Check the actual recovery
        // IDR and dependent pictures, before and after the next GOP.
        const bool sample = resume && (frame == resume || frame == resume + 1 ||
            frame == resume + 5 || frame == resume + 118 || frame == resume + 121 || frame == 600);
        if (sample) std::this_thread::sleep_for(std::chrono::milliseconds(270));
        Require(MV_DecoderPushAnnexB(raw, data.data(), size, frame, key) >= 0, "decoder push");
        if (!sample) continue;

        uint32_t w, h, stride, bytes;
        Require(MV_DecoderGetPreviewSize(raw, &w, &h, &stride, &bytes) >= 0 && bytes, "preview size");
        Pixels pixels(bytes);
        uint64_t id = 0;
        Require(MV_DecoderCopyLatestPreview(raw, pixels.data(), bytes, &id) == 0 && id == frame,
                "missing or stale preview");
        if (!interrupt) reference.push_back(std::move(pixels));
        else Require(reference.at(samples) == pixels, "preview mismatch after recovery");
        ++samples;
    }
    Require(MV_DecoderGetStats(raw, &stats) >= 0 && stats.FormatReady && stats.LastStatus >= 0, "decoder status");
    Require(frame == 600 && resume == 121 && samples == 6 && skipped == (interrupt ? 61 : 0), "unexpected clip or GOP");
    Require(stats.DecodedPictures == frame - skipped && stats.DisplayedFrames == frame - skipped, "lost frames");
    std::cout << (hevc ? "HEVC" : "AVC") << " skipped=" << skipped << " decoded=" << stats.DecodedPictures
              << " displayed=" << stats.DisplayedFrames << " previews=" << samples << '\n';
}

int main(int argc, char** argv)
{
    if (argc != 4 || (std::string(argv[1]) != "hevc" && std::string(argv[1]) != "h264")) return 2;
    try
    {
        std::vector<Pixels> reference;
        for (bool interrupt : {false, true})
            Replay(std::string(argv[1]) == "hevc", argv[2], argv[3], interrupt, reference);
        std::cout << "PASS first recovery IDR and dependent frames match uninterrupted playback\n";
        return 0;
    }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
