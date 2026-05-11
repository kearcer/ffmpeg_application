#include <filesystem>
#include <iostream>
#include <stdexcept>

#include "pipeline/ffmpeg_helpers.h"
#include "pipeline/video_transcode_pipeline.h"

int wmain(int argc, wchar_t* argv[])
{
    ffmpeg_demo::EnableUtf8Console();

    try {
        if (argc != 3) {
            ffmpeg_demo::VideoTranscodePipeline::PrintUsage();
            return argc == 1 ? 0 : 1;
        }

        ffmpeg_demo::VideoTranscodePipeline pipeline;
        pipeline.Run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]));
        return 0;
    }
    catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        return 1;
    }
}
