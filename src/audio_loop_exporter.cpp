#include "../include/audio_loop_exporter.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <system_error>

AudioLoopExporter::AudioLoopExporter() {
    m_status = Status::Idle;
}

void AudioLoopExporter::reset() {
    m_captureBuffer.clear();
    m_status = Status::Idle;
}

void AudioLoopExporter::begin() {
    m_captureBuffer.clear();
    m_captureBuffer.reserve(CaptureSampleCount);
    m_status = Status::Capturing;
}

void AudioLoopExporter::addSamples(
    const int16_t *samples,
    int sampleCount,
    const std::string &filename)
{
    if (m_status != Status::Capturing) {
        return;
    }

    const int remaining = CaptureSampleCount - (int)m_captureBuffer.size();
    const int toCopy = std::min(sampleCount, remaining);
    if (toCopy > 0) {
        m_captureBuffer.insert(
            m_captureBuffer.end(), samples, samples + toCopy);
    }

    if ((int)m_captureBuffer.size() < CaptureSampleCount) {
        return;
    }

    std::vector<int16_t> loop(LoopSampleCount);
    makeSeamlessLoop(
        m_captureBuffer.data(),
        (int)m_captureBuffer.size(),
        LoopSampleCount,
        CrossfadeSampleCount,
        loop.data());

    m_status = writeWavFile(filename, loop.data(), LoopSampleCount)
        ? Status::Completed
        : Status::Failed;

    m_captureBuffer.clear();
}

void AudioLoopExporter::makeSeamlessLoop(
    const int16_t *source,
    int sourceSampleCount,
    int loopSampleCount,
    int fadeSampleCount,
    int16_t *loop)
{
    if (source == nullptr || loop == nullptr || loopSampleCount <= 0) {
        return;
    }

    if (fadeSampleCount > loopSampleCount) {
        fadeSampleCount = loopSampleCount;
    }

    if (fadeSampleCount < 0) {
        fadeSampleCount = 0;
    }

    if (sourceSampleCount < loopSampleCount + fadeSampleCount) {
        // Not enough samples for a crossfade. Copy what is available.
        const int copyCount = std::min(sourceSampleCount, loopSampleCount);
        if (copyCount > 0) {
            std::memcpy(loop, source, sizeof(int16_t) * copyCount);
        }
        if (copyCount < loopSampleCount) {
            std::memset(
                loop + copyCount,
                0,
                sizeof(int16_t) * (loopSampleCount - copyCount));
        }
        return;
    }

    const int loopStart = fadeSampleCount;
    const int untouchedSamples = loopSampleCount - fadeSampleCount;
    if (untouchedSamples > 0) {
        std::memcpy(
            loop,
            source + loopStart,
            sizeof(int16_t) * untouchedSamples);
    }

    // The last fadeSampleCount samples of the loop crossfade into the
    // pre-roll samples captured before the loop start. This makes the last
    // loop sample blend into the sample before loop[0], so the loop point
    // has no discontinuity.
    constexpr double halfPi = 1.57079632679489661923;
    for (int k = 0; k < fadeSampleCount; ++k) {
        const double t = (double)(k + 1) / (double)fadeSampleCount;
        const double earlyGain = std::sin(t * halfPi);
        const double lateGain = std::cos(t * halfPi);

        const double late = source[loopSampleCount + k];
        const double early = source[k];
        const long value = std::lround(lateGain * late + earlyGain * early);
        loop[loopSampleCount - fadeSampleCount + k] =
            (int16_t)std::max(-32768L, std::min(32767L, value));
    }
}

bool AudioLoopExporter::writeWavFile(
    const std::string &filename,
    const int16_t *samples,
    int sampleCount,
    int sampleRate)
{
    if (samples == nullptr || sampleCount < 0 || sampleRate <= 0) {
        return false;
    }

    const std::filesystem::path path(filename);
    if (path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
    }

    FILE *file = std::fopen(filename.c_str(), "wb");
    if (file == nullptr) {
        return false;
    }

    const uint32_t dataSize = (uint32_t)sampleCount * 2;
    const uint32_t riffSize = 36 + dataSize;
    const uint16_t channelCount = 1;
    const uint16_t bitsPerSample = 16;
    const uint16_t blockAlign = channelCount * bitsPerSample / 8;
    const uint32_t byteRate = (uint32_t)sampleRate * blockAlign;

    auto writeU16 = [file](uint16_t value) {
        const uint8_t bytes[2] = {
            (uint8_t)(value & 0xFF),
            (uint8_t)((value >> 8) & 0xFF)
        };
        return std::fwrite(bytes, 1, 2, file) == 2;
    };

    auto writeU32 = [file](uint32_t value) {
        const uint8_t bytes[4] = {
            (uint8_t)(value & 0xFF),
            (uint8_t)((value >> 8) & 0xFF),
            (uint8_t)((value >> 16) & 0xFF),
            (uint8_t)((value >> 24) & 0xFF)
        };
        return std::fwrite(bytes, 1, 4, file) == 4;
    };

    bool ok = true;
    ok = ok && (std::fwrite("RIFF", 1, 4, file) == 4);
    ok = ok && writeU32(riffSize);
    ok = ok && (std::fwrite("WAVE", 1, 4, file) == 4);
    ok = ok && (std::fwrite("fmt ", 1, 4, file) == 4);
    ok = ok && writeU32(16);
    ok = ok && writeU16(1); // PCM
    ok = ok && writeU16(channelCount);
    ok = ok && writeU32((uint32_t)sampleRate);
    ok = ok && writeU32(byteRate);
    ok = ok && writeU16(blockAlign);
    ok = ok && writeU16(bitsPerSample);
    ok = ok && (std::fwrite("data", 1, 4, file) == 4);
    ok = ok && writeU32(dataSize);

    for (int i = 0; i < sampleCount && ok; ++i) {
        const uint16_t value = (uint16_t)samples[i];
        const uint8_t bytes[2] = {
            (uint8_t)(value & 0xFF),
            (uint8_t)((value >> 8) & 0xFF)
        };
        ok = (std::fwrite(bytes, 1, 2, file) == 2);
    }

    if (std::fclose(file) != 0) {
        ok = false;
    }

    return ok;
}
