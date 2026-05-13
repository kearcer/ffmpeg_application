#include "pipeline/video_transcode_pipeline.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace ffmpeg_demo {

void VideoTranscodePipeline::PrintUsage() {
    std::cout << "FFmpeg Pipeline Demo\n\n"
              << "用法:\n"
              << "  ffmpeg_pipeline_demo <输入文件> <输出文件>\n\n"
              << "示例:\n"
              << "  ffmpeg_pipeline_demo media\\input.mp4 media\\pipeline_output.mp4\n\n"
              << "这个示例专门用于学习 FFmpeg API 的完整视频转码流水线：\n"
              << "  1) 解封装输入/输出\n"
              << "  2) 解码输入/输出\n"
              << "  3) 预处理输入/输出\n"
              << "  4) 编码输入/输出\n"
              << "  5) 封装输入/输出\n";
}

void VideoTranscodePipeline::Run(const std::filesystem::path &inputPath, const std::filesystem::path &outputPath) {
    if (!std::filesystem::exists(inputPath)) {
        throw std::runtime_error("Input file does not exist.");
    }

    if (outputPath.has_parent_path()) {
        std::filesystem::create_directories(outputPath.parent_path());
    }

    mLogger.LogSection("OPEN INPUT / DEMUX SETUP");
    mDemuxerPtr = std::make_unique<Demuxer>(inputPath, mLogger);
    mDemuxerPtr->Open();

    mDecoderPtr = std::make_unique<Decoder>(*mDemuxerPtr, mLogger);
    mDecoderPtr->Open();

    mLogger.LogSection("ENCODER / MUXER SETUP");
    mDecoderPtr->LogInputSummary();

    mEncoderPtr = std::make_unique<Encoder>(*mDemuxerPtr, *mDecoderPtr, mLogger);
    mEncoderPtr->Open();
    mEncoderPtr->LogOutputSummary();

    mMuxerPtr = std::make_unique<Muxer>(outputPath, *mEncoderPtr, mLogger);
    mMuxerPtr->Open();

    mLogger.LogSection("ALLOCATE WORK BUFFERS");
    mPreprocessorPtr = std::make_unique<FramePreprocessor>(*mDemuxerPtr, *mDecoderPtr, *mEncoderPtr, mLogger);
    mPreprocessorPtr->Open();

    mLogger.LogSection("TRANSCODE LOOP");
    ProcessPackets();

    mLogger.LogSection("FLUSH DECODER");
    mDecoderPtr->Flush();
    DrainDecodedFrames();

    mLogger.LogSection("FLUSH ENCODER");
    mEncoderPtr->Flush();
    DrainEncodedPackets("encoder flush");

    mLogger.LogSection("WRITE TRAILER");
    mMuxerPtr->WriteTrailer();
    mLogger.LogMessage("MUX", "OUT", "trailer written. Finished file: " + mMuxerPtr->GetOutputPathUTF8());
}

void VideoTranscodePipeline::ProcessPackets() {
    while (mDemuxerPtr->ReadNextVideoPacket()) {
        mDecoderPtr->SendPacket(mDemuxerPtr->GetCurrentPacket());
        mDemuxerPtr->ReleaseCurrentPacket();
        DrainDecodedFrames();
    }

    mLogger.LogMessage("DEMUX", "OUT", "end of input container reached.");
}

void VideoTranscodePipeline::DrainDecodedFrames() {
    while (mDecoderPtr->ReceiveFrame()) {
        mPreprocessorPtr->Transform(mDecoderPtr->GetCurrentFrame());
        mEncoderPtr->SendFrame(mPreprocessorPtr->GetCurrentFrame());
        DrainEncodedPackets("a preprocessed frame reached the encoder");
        mDecoderPtr->ReleaseCurrentFrame();
    }
}

void VideoTranscodePipeline::DrainEncodedPackets(const std::string_view reason) {
    while (mEncoderPtr->ReceivePacket()) {
        mMuxerPtr->WritePacket(mEncoderPtr->GetCurrentPacket(), reason);
        mEncoderPtr->ReleaseCurrentPacket();
    }
}

} // namespace ffmpeg_demo
