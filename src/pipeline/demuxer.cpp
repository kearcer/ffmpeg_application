#include "pipeline/demuxer.h"

#include <stdexcept>

namespace ffmpeg_demo {

Demuxer::Demuxer(std::filesystem::path inputPath, const PipelineLogger& logger)
    : inputPath_(std::move(inputPath)),
      logger_(logger),
      currentPacket_(MakePacket())
{
}

void Demuxer::Open()
{
    inputPathUtf8_ = WideToUtf8(inputPath_.wstring());

    logger_.LogMessage("DEMUX", "IN", "source container file: " + inputPathUtf8_);

    AVFormatContext* rawContext = nullptr;
    ThrowIfError(avformat_open_input(&rawContext, inputPathUtf8_.c_str(), nullptr, nullptr), "avformat_open_input");
    formatContext_.reset(rawContext);
    ThrowIfError(avformat_find_stream_info(formatContext_.get(), nullptr), "avformat_find_stream_info");

    videoStreamIndex_ = av_find_best_stream(formatContext_.get(), AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    ThrowIfError(videoStreamIndex_, "av_find_best_stream");
}

bool Demuxer::ReadNextVideoPacket()
{
    while (true) {
        const int readResult = av_read_frame(formatContext_.get(), currentPacket_.get());
        if (readResult == AVERROR_EOF) {
            return false;
        }
        ThrowIfError(readResult, "av_read_frame");

        if (currentPacket_->stream_index != videoStreamIndex_) {
            if (!announcedNonVideoSkip_) {
                logger_.LogMessage("DEMUX", "OUT", "non-video streams exist and will be skipped in this learning demo.");
                announcedNonVideoSkip_ = true;
            }
            av_packet_unref(currentPacket_.get());
            continue;
        }

        logger_.LogPacket("DEMUX", "OUT", *currentPacket_, VideoTimeBase());
        return true;
    }
}

void Demuxer::ReleaseCurrentPacket()
{
    av_packet_unref(currentPacket_.get());
}

const AVPacket& Demuxer::CurrentPacket() const
{
    return *currentPacket_;
}

const AVFormatContext& Demuxer::FormatContext() const
{
    return *formatContext_;
}

const AVStream& Demuxer::VideoStream() const
{
    return *formatContext_->streams[videoStreamIndex_];
}

const AVCodecParameters& Demuxer::VideoCodecParameters() const
{
    return *VideoStream().codecpar;
}

AVRational Demuxer::VideoTimeBase() const
{
    return VideoStream().time_base;
}

AVRational Demuxer::GuessFrameRate() const
{
    AVRational frameRate = av_guess_frame_rate(formatContext_.get(), formatContext_->streams[videoStreamIndex_], nullptr);
    if (frameRate.num <= 0 || frameRate.den <= 0) {
        frameRate = AVRational{25, 1};
    }
    return frameRate;
}

int Demuxer::VideoStreamIndex() const
{
    return videoStreamIndex_;
}

const std::string& Demuxer::InputPathUtf8() const
{
    return inputPathUtf8_;
}

}  // namespace ffmpeg_demo
