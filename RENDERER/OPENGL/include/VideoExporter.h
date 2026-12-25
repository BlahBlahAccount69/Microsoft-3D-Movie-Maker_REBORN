#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace reborn {

enum class VideoFormat {
    Mp4,
    WebM,
    Matroska,
    QuickTime,
    Avi,
    Gif
};

struct VideoExportSettings {
    std::string ffmpegPath; // Empty uses the bundled encoder beside the application.
    std::string outputPath;
    int width = 1920;
    int height = 1080;
    int framesPerSecond = 30;
    int quality = 20; // CRF: lower is higher quality; range depends on format.
    std::string preset = "medium";
    VideoFormat format = VideoFormat::Mp4;
};

// Streams top-down RGBA frames to the application-bundled encoder through stdin.
// Leave ffmpegPath empty to use <application>/tools/ffmpeg/bin/ffmpeg.exe.
// Audio is deliberately not muxed by this video-only interface.
class VideoExporter {
public:
    VideoExporter() = default;
    ~VideoExporter();
    VideoExporter(const VideoExporter&) = delete;
    VideoExporter& operator=(const VideoExporter&) = delete;

    bool Begin(const VideoExportSettings& settings, std::string* error = nullptr);
    bool WriteFrame(const std::uint8_t* rgba, int width, int height,
                    std::size_t rowStrideBytes, std::string* error = nullptr);
    bool Finish(std::string* error = nullptr);
    void Cancel();
    bool IsWriting() const { return _writing; }
    std::uint64_t FramesWritten() const { return _framesWritten; }

private:
    void* _process = nullptr;
    void* _stdinWrite = nullptr;
    VideoExportSettings _settings;
    std::uint64_t _framesWritten = 0;
    bool _writing = false;
};

} // namespace reborn
