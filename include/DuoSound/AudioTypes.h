#pragma once
#include <QString>
#include <cstdint>

namespace duosound {
struct AudioFormat {
    uint32_t sampleRate = 48000;
    uint16_t channels = 2;
    uint16_t bitsPerSample = 32;
    bool floatingPoint = true;
    QString description() const { return QStringLiteral("%1 Hz, %2 ch, %3-bit %4").arg(sampleRate).arg(channels).arg(bitsPerSample).arg(floatingPoint ? "float" : "PCM"); }
};
struct BufferStatistics {
    uint64_t writtenFrames = 0;
    uint64_t readFrames = 0;
    uint64_t droppedFrames = 0;
    uint64_t underrunFrames = 0;
    uint32_t queuedFrames = 0;
};
}
