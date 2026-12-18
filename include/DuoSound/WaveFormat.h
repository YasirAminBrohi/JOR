#pragma once
#include <windows.h>
#include <mmreg.h>
#include <ksmedia.h>
#include <QString>
namespace duosound {
inline bool validateWaveFormat(const WAVEFORMATEX* f, QString& error) {
    if (!f || !f->nSamplesPerSec || !f->nChannels || f->nChannels > 2) { error="Only mono and stereo audio formats are supported; choose a stereo endpoint."; return false; }
    bool floating = false, pcm = false;
    if (f->wFormatTag == WAVE_FORMAT_EXTENSIBLE) {
        if (f->cbSize < sizeof(WAVEFORMATEXTENSIBLE)-sizeof(WAVEFORMATEX)) { error="Invalid extended audio format."; return false; }
        const auto* ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(f);
        floating = ext->SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;
        pcm = ext->SubFormat == KSDATAFORMAT_SUBTYPE_PCM;
        if (!ext->Samples.wValidBitsPerSample || ext->Samples.wValidBitsPerSample > f->wBitsPerSample || (floating && ext->Samples.wValidBitsPerSample != 32)) { error="Unsupported valid-bit depth."; return false; }
        if (pcm && ext->Samples.wValidBitsPerSample != f->wBitsPerSample && !(f->wBitsPerSample == 32 && ext->Samples.wValidBitsPerSample == 24)) { error="Unsupported PCM container and valid-bit combination."; return false; }
    } else { floating = f->wFormatTag == WAVE_FORMAT_IEEE_FLOAT; pcm = f->wFormatTag == WAVE_FORMAT_PCM; }
    if ((!floating && !pcm) || (floating && f->wBitsPerSample != 32) || (pcm && f->wBitsPerSample != 8 && f->wBitsPerSample != 16 && f->wBitsPerSample != 24 && f->wBitsPerSample != 32) || f->nBlockAlign != f->nChannels*(f->wBitsPerSample/8)) { error="Unsupported or invalid PCM/float audio format."; return false; }
    return true;
}
}
