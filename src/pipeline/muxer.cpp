#include "pipeline/muxer.h"

#include <stdexcept>

namespace ffmpeg_demo {

Muxer::Muxer(std::filesystem::path outputPath, Encoder &encoder, const PipelineLogger &logger)
    : mOutputPath(std::move(outputPath)), mEncoder(encoder), mLogger(logger) {}

void Muxer::Open() {
    mOutputPathUTF8 = ConvertWideToUTF8(mOutputPath.wstring());

    AVFormatContext *rawContext = nullptr;
    ThrowIfError(avformat_alloc_output_context2(&rawContext, nullptr, nullptr, mOutputPathUTF8.c_str()),
                 "avformat_alloc_output_context2");
    mFormatContextPtr.reset(rawContext);

    mOutputVideoStreamPtr = avformat_new_stream(mFormatContextPtr.get(), nullptr);
    if (mOutputVideoStreamPtr == nullptr) {
        throw std::runtime_error("avformat_new_stream returned null.");
    }

    if (mFormatContextPtr->oformat->flags & AVFMT_GLOBALHEADER) {
        mEncoder.EnableGlobalHeader();
    }

    ThrowIfError(avcodec_parameters_from_context(mOutputVideoStreamPtr->codecpar, &mEncoder.GetContext()),
                 "avcodec_parameters_from_context");
    mOutputVideoStreamPtr->time_base = mEncoder.GetContext().time_base;
    mOutputVideoStreamPtr->avg_frame_rate = mEncoder.GetContext().framerate;

    mLogger.LogMessage("MUX", "OUT", "target container file: " + mOutputPathUTF8);

    if (!(mFormatContextPtr->oformat->flags & AVFMT_NOFILE)) {
        ThrowIfError(avio_open(&mFormatContextPtr->pb, mOutputPathUTF8.c_str(), AVIO_FLAG_WRITE), "avio_open");
    }
    ThrowIfError(avformat_write_header(mFormatContextPtr.get(), nullptr), "avformat_write_header");
}

void Muxer::WritePacket(AVPacket &packet, const std::string_view reason) {
    av_packet_rescale_ts(&packet, mEncoder.GetContext().time_base, mOutputVideoStreamPtr->time_base);
    packet.stream_index = mOutputVideoStreamPtr->index;

    mLogger.LogPacket("MUX", "IN", packet, mOutputVideoStreamPtr->time_base);
    ThrowIfError(av_interleaved_write_frame(mFormatContextPtr.get(), &packet), "av_interleaved_write_frame");
    mLogger.LogMessage("MUX", "OUT", std::string("wrote packet to container because: ") + std::string(reason));
}

void Muxer::WriteTrailer() {
    ThrowIfError(av_write_trailer(mFormatContextPtr.get()), "av_write_trailer");
}

const AVStream &Muxer::GetVideoStream() const {
    return *mOutputVideoStreamPtr;
}

const std::string &Muxer::GetOutputPathUTF8() const {
    return mOutputPathUTF8;
}

} // namespace ffmpeg_demo
