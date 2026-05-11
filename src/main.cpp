#include <windows.h>

#include <fcntl.h>
#include <io.h>

#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

void EnableUnicodeConsole()
{
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stderr), _O_U16TEXT);
}

std::wstring QuoteForWindowsCommandLine(const std::wstring& value)
{
    if (value.empty()) {
        return L"\"\"";
    }

    const bool needsQuotes = value.find_first_of(L" \t\n\v\"") != std::wstring::npos;
    if (!needsQuotes) {
        return value;
    }

    std::wstring result;
    result.push_back(L'\"');

    std::size_t backslashCount = 0;
    for (wchar_t ch : value) {
        if (ch == L'\\') {
            ++backslashCount;
            continue;
        }

        if (ch == L'\"') {
            result.append(backslashCount * 2 + 1, L'\\');
            result.push_back(ch);
            backslashCount = 0;
            continue;
        }

        if (backslashCount > 0) {
            result.append(backslashCount, L'\\');
            backslashCount = 0;
        }

        result.push_back(ch);
    }

    if (backslashCount > 0) {
        result.append(backslashCount * 2, L'\\');
    }

    result.push_back(L'\"');
    return result;
}

std::filesystem::path FindFfmpegExecutable()
{
    const auto workspaceRoot = std::filesystem::current_path();
    const auto ffmpegPath = workspaceRoot / "third_party" / "ffmpeg" / "bin" / "ffmpeg.exe";
    if (!std::filesystem::exists(ffmpegPath)) {
        throw std::runtime_error("Cannot find third_party/ffmpeg/bin/ffmpeg.exe. Make sure the working directory is the workspace root.");
    }

    return ffmpegPath;
}

std::wstring BuildTranscodeCommandLine(const std::filesystem::path& ffmpegExe,
                                       const std::filesystem::path& inputFile,
                                       const std::filesystem::path& outputFile)
{
    std::wstringstream command;
    command << QuoteForWindowsCommandLine(ffmpegExe.wstring())
            << L" -y"
            << L" -i " << QuoteForWindowsCommandLine(inputFile.wstring())
            << L" -c:v mpeg4 -q:v 5"
            << L" -c:a aac -b:a 128k "
            << QuoteForWindowsCommandLine(outputFile.wstring());
    return command.str();
}

int RunProcessAndWait(const std::wstring& commandLine)
{
    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo{};
    std::vector<wchar_t> mutableCommand(commandLine.begin(), commandLine.end());
    mutableCommand.push_back(L'\0');

    const BOOL created = CreateProcessW(
        nullptr,
        mutableCommand.data(),
        nullptr,
        nullptr,
        TRUE,
        0,
        nullptr,
        nullptr,
        &startupInfo,
        &processInfo);

    if (!created) {
        const DWORD errorCode = GetLastError();
        throw std::runtime_error("CreateProcessW failed. Win32 error: " + std::to_string(errorCode));
    }

    WaitForSingleObject(processInfo.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(processInfo.hProcess, &exitCode);

    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);
    return static_cast<int>(exitCode);
}

void PrintUsage()
{
    std::wcout << L"FFmpeg Starter\n\n"
               << L"用法:\n"
               << L"  ffmpeg_starter transcode <输入文件> <输出文件>\n\n"
               << L"示例:\n"
               << L"  ffmpeg_starter transcode media\\input.mp4 media\\output.mp4\n\n"
               << L"这个示例程序会调用工作区 third_party\\ffmpeg\\bin 目录下的 ffmpeg.exe，执行最简单的 MPEG-4 + AAC 转码。\n";
}

}  // namespace

int wmain(int argc, wchar_t* argv[])
{
    EnableUnicodeConsole();

    try {
        if (argc < 2) {
            PrintUsage();
            return 0;
        }

        const std::wstring command = argv[1];
        if (command != L"transcode") {
            PrintUsage();
            return 1;
        }

        if (argc != 4) {
            std::wcerr << L"参数数量不对，请提供输入和输出文件路径。\n\n";
            PrintUsage();
            return 1;
        }

        const std::filesystem::path inputFile = argv[2];
        const std::filesystem::path outputFile = argv[3];

        if (!std::filesystem::exists(inputFile)) {
            std::wcerr << L"输入文件不存在: " << inputFile.wstring() << L"\n";
            return 1;
        }

        const auto ffmpegExe = FindFfmpegExecutable();
        const auto commandLine = BuildTranscodeCommandLine(ffmpegExe, inputFile, outputFile);

        std::wcout << L"即将执行的命令:\n" << commandLine << L"\n\n";
        const int exitCode = RunProcessAndWait(commandLine);

        if (exitCode != 0) {
            std::wcerr << L"转码失败，ffmpeg 退出码: " << exitCode << L"\n";
            return exitCode;
        }

        std::wcout << L"转码完成，输出文件: " << outputFile.wstring() << L"\n";
        return 0;
    }
    catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        return 1;
    }
}
