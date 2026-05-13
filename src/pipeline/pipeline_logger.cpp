#include "pipeline/pipeline_logger.h"

#include <iostream>
#include <string>

namespace ffmpeg_demo {

void PipelineLogger::EnsureLogFileReady() const {
    if (mIsLogFileReady) {
        return;
    }

    mLogFilePath = std::filesystem::current_path() / "logs" / "ffmpeg_pipeline_demo.log";
    std::filesystem::create_directories(mLogFilePath.parent_path());
    mLogFileStream.open(mLogFilePath, std::ios::out | std::ios::trunc);

    if (!mLogFileStream.is_open()) {
        throw std::runtime_error("Failed to open log file: " + mLogFilePath.string());
    }

    mIsLogFileReady = true;
}

void PipelineLogger::WriteLogLine(const std::string &message) const {
    std::lock_guard<std::mutex> lock(mLogMutex);
    EnsureLogFileReady();
    mLogFileStream << message << '\n';
    mLogFileStream.flush();
}

void PipelineLogger::WriteProgressLine(const std::string &message) const {
    WriteLogLine(message);
    std::cout << message << '\n';
}

void PipelineLogger::LogSection(const std::string_view title) const {
    WriteProgressLine(std::string("\n========== ") + std::string(title) + " ==========");
}

void PipelineLogger::LogMessage(const std::string_view stage, const std::string_view direction,
                                const std::string_view message) const {
    WriteProgressLine(std::string("[") + std::string(stage) + ' ' + std::string(direction) + "] " +
                      std::string(message));
}

void PipelineLogger::LogPacket(const std::string_view stage, const std::string_view direction, const AVPacket &packet,
                               const AVRational timeBase) const {
    WriteLogLine(std::string("[") + std::string(stage) + ' ' + std::string(direction) + "] packet" + " stream=" +
                 std::to_string(packet.stream_index) + " pts=" + ConvertTimestampToString(packet.pts, timeBase) +
                 " dts=" + ConvertTimestampToString(packet.dts, timeBase) +
                 " duration=" + ConvertTimestampToString(packet.duration, timeBase) +
                 " size=" + std::to_string(packet.size) + " flags=" + std::to_string(packet.flags));
}

void PipelineLogger::LogFrame(const std::string_view stage, const std::string_view direction, const AVFrame &frame,
                              const AVRational timeBase) const {
    const bool isKeyFrame = (frame.flags & AV_FRAME_FLAG_KEY) != 0;

    WriteLogLine(std::string("[") + std::string(stage) + ' ' + std::string(direction) + "] frame" +
                 " pts=" + ConvertTimestampToString(frame.pts, timeBase) +
                 " best_effort_pts=" + ConvertTimestampToString(frame.best_effort_timestamp, timeBase) +
                 " size=" + std::to_string(frame.width) + 'x' + std::to_string(frame.height) +
                 " format=" + GetPixelFormatName(static_cast<AVPixelFormat>(frame.format)) +
                 " key_frame=" + std::string(isKeyFrame ? "1" : "0"));
}

} // namespace ffmpeg_demo
