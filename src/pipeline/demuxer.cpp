#include "pipeline/demuxer.h"

#include <stdexcept>

namespace ffmpeg_demo {

Demuxer::Demuxer(std::filesystem::path inputPath, const PipelineLogger &logger)
    : mInputPath(std::move(inputPath)), mLogger(logger), mCurrentPacketPtr(MakePacket()) {}

void Demuxer::Open() {
    mInputPathUTF8 = ConvertWideToUTF8(mInputPath.wstring());

    mLogger.LogMessage("DEMUX", "IN", "source container file: " + mInputPathUTF8);

    AVFormatContext *rawContext = nullptr;
    ThrowIfError(avformat_open_input(&rawContext, mInputPathUTF8.c_str(), nullptr, nullptr), "avformat_open_input");
    mFormatContextPtr.reset(rawContext);
    ThrowIfError(avformat_find_stream_info(mFormatContextPtr.get(), nullptr), "avformat_find_stream_info");

    mVideoStreamIndex = av_find_best_stream(mFormatContextPtr.get(), AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    ThrowIfError(mVideoStreamIndex, "av_find_best_stream");
}

bool Demuxer::ReadNextVideoPacket() {
    while (true) {
        const int32_t readResult = av_read_frame(mFormatContextPtr.get(), mCurrentPacketPtr.get());
        if (readResult == AVERROR_EOF) {
            return false;
        }
        ThrowIfError(readResult, "av_read_frame");

        if (mCurrentPacketPtr->stream_index != mVideoStreamIndex) {
            if (!mHasLoggedNonVideoSkip) {
                mLogger.LogMessage("DEMUX", "OUT",
                                   "non-video streams exist and will be skipped in this learning demo.");
                mHasLoggedNonVideoSkip = true;
            }
            av_packet_unref(mCurrentPacketPtr.get());
            continue;
        }

        mLogger.LogPacket("DEMUX", "OUT", *mCurrentPacketPtr, GetVideoTimeBase());
        return true;
    }
}

void Demuxer::ReleaseCurrentPacket() {
    av_packet_unref(mCurrentPacketPtr.get());
}

const AVPacket &Demuxer::GetCurrentPacket() const {
    return *mCurrentPacketPtr;
}

const AVFormatContext &Demuxer::GetFormatContext() const {
    return *mFormatContextPtr;
}

const AVStream &Demuxer::GetVideoStream() const {
    return *mFormatContextPtr->streams[mVideoStreamIndex];
}

const AVCodecParameters &Demuxer::GetVideoCodecParameters() const {
    return *GetVideoStream().codecpar;
}

AVRational Demuxer::GetVideoTimeBase() const {
    return GetVideoStream().time_base;
}

AVRational Demuxer::GuessFrameRate() const {
    AVRational frameRate =
        av_guess_frame_rate(mFormatContextPtr.get(), mFormatContextPtr->streams[mVideoStreamIndex], nullptr);
    if (frameRate.num <= 0 || frameRate.den <= 0) {
        frameRate = AVRational{25, 1};
    }
    return frameRate;
}

int32_t Demuxer::GetVideoStreamIndex() const {
    return mVideoStreamIndex;
}

const std::string &Demuxer::GetInputPathUTF8() const {
    return mInputPathUTF8;
}

} // namespace ffmpeg_demo
