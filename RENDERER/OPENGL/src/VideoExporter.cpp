#include "VideoExporter.h"

#include <algorithm>
#include <limits>
#include <iterator>
#include <sstream>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace reborn {
namespace {

bool ToWide(const std::string& input, std::wstring& output) {
    if (input.empty()) { output.clear(); return true; }
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                          input.c_str(), -1, nullptr, 0);
    if (count <= 0) return false;
    std::vector<wchar_t> buffer(static_cast<std::size_t>(count));
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, input.c_str(),
                             -1, buffer.data(), count))
        return false;
    output.assign(buffer.data());
    return true;
}

std::wstring QuoteArgument(const std::wstring& value) {
    std::wstring result = L"\"";
    unsigned int slashes = 0;
    for (wchar_t ch : value) {
        if (ch == L'\\') { ++slashes; continue; }
        if (ch == L'"') {
            result.append(slashes * 2 + 1, L'\\');
            result.push_back(ch);
        } else {
            result.append(slashes, L'\\');
            result.push_back(ch);
        }
        slashes = 0;
    }
    result.append(slashes * 2, L'\\');
    result.push_back(L'"');
    return result;
}

const wchar_t* Muxer(VideoFormat format) {
    switch (format) {
    case VideoFormat::Mp4: return L"mp4";
    case VideoFormat::WebM: return L"webm";
    case VideoFormat::Matroska: return L"matroska";
    case VideoFormat::QuickTime: return L"mov";
    case VideoFormat::Avi: return L"avi";
    case VideoFormat::Gif: return L"gif";
    }
    return nullptr;
}

bool ResolveBundledEncoder(std::wstring& path) {
    wchar_t executable[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(nullptr, executable, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return false;
    std::wstring base(executable, length);
    const std::size_t slash = base.find_last_of(L"\\\\/");
    if (slash == std::wstring::npos) return false;
    base.resize(slash + 1);
    path = base + L"tools\\\\ffmpeg\\\\bin\\\\ffmpeg.exe";
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
           !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

bool BuildArguments(const VideoExportSettings& s, std::wstring& command) {
    std::wstring ffmpeg, output, preset;
    static const char* allowedPresets[] = {
        "ultrafast", "superfast", "veryfast", "faster", "fast",
        "medium", "slow", "slower", "veryslow"
    };
    if (std::find(std::begin(allowedPresets), std::end(allowedPresets),
                  s.preset) == std::end(allowedPresets))
        return false;
    if (s.ffmpegPath.empty()) {
        if (!ResolveBundledEncoder(ffmpeg)) return false;
    } else if (!ToWide(s.ffmpegPath, ffmpeg)) {
        return false;
    }
    if (!ToWide(s.outputPath, output) || !ToWide(s.preset, preset) ||
        ffmpeg.empty() || output.empty())
        return false;

    std::wostringstream args;
    args << QuoteArgument(ffmpeg)
         << L" -hide_banner -loglevel error -nostats -y"
         << L" -f rawvideo -pixel_format rgba -video_size "
         << s.width << L"x" << s.height
         << L" -framerate " << s.framesPerSecond
         << L" -i pipe:0 -an";

    switch (s.format) {
    case VideoFormat::Mp4:
    case VideoFormat::Matroska:
    case VideoFormat::QuickTime:
        args << L" -c:v libx264 -preset " << preset
             << L" -crf " << s.quality << L" -pix_fmt yuv420p";
        if (s.format == VideoFormat::Mp4)
            args << L" -movflags +faststart";
        break;
    case VideoFormat::WebM:
        args << L" -c:v libvpx-vp9 -deadline good -cpu-used 2"
             << L" -b:v 0 -crf " << s.quality;
        break;
    case VideoFormat::Avi:
        args << L" -c:v mjpeg -q:v " << std::max(2, std::min(31, s.quality))
             << L" -pix_fmt yuvj420p";
        break;
    case VideoFormat::Gif:
        args << L" -vf fps=15 -loop 0 -f gif";
        break;
    default:
        return false;
    }
    if (s.format != VideoFormat::Gif)
        args << L" -f " << Muxer(s.format);
    args << L" " << QuoteArgument(output);
    command = args.str();
    return true;
}

void SetError(std::string* error, const char* message) {
    if (error) *error = message;
}

} // namespace

VideoExporter::~VideoExporter() { Cancel(); }

bool VideoExporter::Begin(const VideoExportSettings& settings, std::string* error) {
    if (_writing) { SetError(error, "An export is already running."); return false; }
    if (settings.outputPath.empty() || settings.ffmpegPath.empty() ||
        settings.width <= 0 || settings.height <= 0 ||
        settings.framesPerSecond <= 0 || settings.framesPerSecond > 240 ||
        settings.quality < 0 || settings.quality > 63) {
        SetError(error, "Invalid output path, encoder path, dimensions or frame rate.");
        return false;
    }
    if (settings.format != VideoFormat::Gif &&
        ((settings.width & 1) || (settings.height & 1))) {
        SetError(error, "This export profile requires even width and height.");
        return false;
    }
    if (settings.width > 16384 || settings.height > 16384 ||
        static_cast<std::size_t>(settings.width) >
            std::numeric_limits<std::size_t>::max() /
            static_cast<std::size_t>(settings.height) / 4) {
        SetError(error, "Frame dimensions are too large.");
        return false;
    }

    std::wstring command;
    if (!BuildArguments(settings, command)) {
        SetError(error, "The bundled video encoder is missing or the export settings are invalid.");
        return false;
    }

    SECURITY_ATTRIBUTES security{};
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;
    HANDLE childRead = nullptr;
    HANDLE parentWrite = nullptr;
    if (!CreatePipe(&childRead, &parentWrite, &security, 1u << 20)) {
        SetError(error, "Could not create the FFmpeg input pipe.");
        return false;
    }
    SetHandleInformation(parentWrite, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = childRead;
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION* process = new PROCESS_INFORMATION{};
    const BOOL created = CreateProcessW(nullptr, command.data(), nullptr, nullptr,
        TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, process);
    CloseHandle(childRead);
    if (!created) {
        CloseHandle(parentWrite);
        delete process;
        SetError(error, "The built-in video encoder could not start.");
        return false;
    }

    CloseHandle(process->hThread);
    _process = process;
    _stdinWrite = parentWrite;
    _settings = settings;
    _framesWritten = 0;
    _writing = true;
    return true;
}

bool VideoExporter::WriteFrame(const std::uint8_t* rgba, int width, int height,
                               std::size_t rowStrideBytes, std::string* error) {
    if (!_writing || !rgba || width != _settings.width || height != _settings.height) {
        SetError(error, "Frame does not match the active export dimensions.");
        return false;
    }
    const std::size_t rowBytes = static_cast<std::size_t>(width) * 4;
    if (rowStrideBytes < rowBytes) {
        SetError(error, "RGBA row stride is smaller than the frame width.");
        return false;
    }
    HANDLE pipe = static_cast<HANDLE>(_stdinWrite);
    for (int y = 0; y < height; ++y) {
        const std::uint8_t* row = rgba + static_cast<std::size_t>(y) * rowStrideBytes;
        std::size_t remaining = rowBytes;
        while (remaining) {
            const DWORD chunk = static_cast<DWORD>(
                std::min<std::size_t>(remaining, 1u << 20));
            DWORD written = 0;
            if (!WriteFile(pipe, row, chunk, &written, nullptr) || written == 0) {
                SetError(error, "FFmpeg stopped accepting video frames.");
                Cancel();
                return false;
            }
            row += written;
            remaining -= written;
        }
    }
    ++_framesWritten;
    return true;
}

bool VideoExporter::Finish(std::string* error) {
    if (!_writing) { SetError(error, "No video export is active."); return false; }
    CloseHandle(static_cast<HANDLE>(_stdinWrite));
    _stdinWrite = nullptr;
    PROCESS_INFORMATION* process = static_cast<PROCESS_INFORMATION*>(_process);
    const DWORD wait = WaitForSingleObject(process->hProcess, INFINITE);
    DWORD exitCode = STILL_ACTIVE;
    const bool queried = GetExitCodeProcess(process->hProcess, &exitCode) != FALSE;
    CloseHandle(process->hProcess);
    delete process;
    _process = nullptr;
    _writing = false;
    if (wait != WAIT_OBJECT_0 || !queried || exitCode != 0) {
        SetError(error, "FFmpeg failed while finalising the video file.");
        return false;
    }
    return true;
}

void VideoExporter::Cancel() {
    if (_stdinWrite) {
        CloseHandle(static_cast<HANDLE>(_stdinWrite));
        _stdinWrite = nullptr;
    }
    if (_process) {
        PROCESS_INFORMATION* process = static_cast<PROCESS_INFORMATION*>(_process);
        TerminateProcess(process->hProcess, 1);
        WaitForSingleObject(process->hProcess, 5000);
        CloseHandle(process->hProcess);
        delete process;
        _process = nullptr;
    }
    _writing = false;
    _framesWritten = 0;
}

} // namespace reborn

#else

namespace reborn {
VideoExporter::~VideoExporter() = default;
bool VideoExporter::Begin(const VideoExportSettings&, std::string* error) {
    if (error) *error = "The FFmpeg process exporter currently requires Windows.";
    return false;
}
bool VideoExporter::WriteFrame(const std::uint8_t*, int, int, std::size_t,
                               std::string* error) {
    if (error) *error = "No export is active on this platform.";
    return false;
}
bool VideoExporter::Finish(std::string* error) {
    if (error) *error = "No export is active on this platform.";
    return false;
}
void VideoExporter::Cancel() {}
} // namespace reborn

#endif
