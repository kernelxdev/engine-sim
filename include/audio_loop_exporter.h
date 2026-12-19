#ifndef ATG_ENGINE_SIM_AUDIO_LOOP_EXPORTER_H
#define ATG_ENGINE_SIM_AUDIO_LOOP_EXPORTER_H

#include <cstdint>
#include <string>
#include <vector>

class AudioLoopExporter {
public:
    static constexpr int SampleRate = 44100;
    static constexpr int LoopSampleCount = SampleRate / 2; // 0.5 seconds
    static constexpr int CrossfadeSampleCount = SampleRate / 20; // 50 ms
    static constexpr int CaptureSampleCount =
        LoopSampleCount + CrossfadeSampleCount;

    enum class Status {
        Idle,
        Capturing,
        Completed,
        Failed
    };

public:
    AudioLoopExporter();

    void reset();
    void begin();

    void addSamples(
        const int16_t *samples,
        int sampleCount,
        const std::string &filename);

    Status getStatus() const { return m_status; }
    bool isCapturing() const { return m_status == Status::Capturing; }
    int getCapturedSampleCount() const { return (int)m_captureBuffer.size(); }

    static void makeSeamlessLoop(
        const int16_t *source,
        int sourceSampleCount,
        int loopSampleCount,
        int fadeSampleCount,
        int16_t *loop);

    static bool writeWavFile(
        const std::string &filename,
        const int16_t *samples,
        int sampleCount,
        int sampleRate = SampleRate);

protected:
    std::vector<int16_t> m_captureBuffer;
    Status m_status;
};

#endif /* ATG_ENGINE_SIM_AUDIO_LOOP_EXPORTER_H */
