// Copyright (c) 2026-present Sparky Studios. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <cmath>
#include <iostream>

#include <src/Codec.h>

namespace
{
    constexpr AmUInt32 kSampleRate = 48000;
    constexpr AmUInt64 kFrames = 50000;

    int gFailures = 0;

    void Expect(bool condition, const char* what, int detail)
    {
        if (condition)
            return;

        ++gFailures;
        std::cerr << "[KO] " << what << " (" << detail << ")" << std::endl;
    }

    AudioBuffer MakeTones(AmUInt16 channels)
    {
        // Each channel has its own level, to tell them apart.
        AudioBuffer buffer(kFrames, channels);
        for (AmUInt16 c = 0; c < channels; ++c)
            for (AmUInt64 i = 0; i < kFrames; ++i)
                buffer[c][i] = 0.1f * static_cast<AmReal32>(c + 1) * std::sin(0.05f * static_cast<AmReal32>(i));

        return buffer;
    }

    bool Encode(FlacCodec& codec, const char* path, AudioBuffer& buffer, AmUInt16 bits)
    {
        SoundFormat format{};
        format.SetAll(
            kSampleRate, buffer.GetChannelCount(), bits, kFrames, buffer.GetChannelCount() * sizeof(AmReal32),
            eAudioSampleFormat_Float32);

        auto encoder = codec.CreateEncoder();
        encoder->SetFormat(format);
        if (!encoder->Open(std::make_shared<DiskFile>(path, eFileOpenMode_Write)))
            return false;

        const bool written = encoder->Write(&buffer, 0, kFrames) == kFrames;
        return encoder->Close() && written;
    }

    double Difference(const AudioBuffer& a, AmUInt64 aOffset, const AudioBuffer& b, AmUInt64 bOffset, AmUInt64 frames)
    {
        double worst = 0.0;
        for (AmUInt16 c = 0; c < a.GetChannelCount(); ++c)
            for (AmUInt64 i = 0; i < frames; ++i)
                worst = std::max(worst, static_cast<double>(std::abs(a[c][aOffset + i] - b[c][bOffset + i])));

        return worst;
    }

    void TestStreaming(Codec::Decoder& decoder, const AudioBuffer& loaded, AmUInt64 chunk)
    {
        AudioBuffer buffer(chunk + 10, loaded.GetChannelCount());

        // Out of order, and written after an offset in the buffer.
        for (const AmUInt64 position : { AmUInt64(20000), AmUInt64(0), chunk, kFrames - chunk })
        {
            const AmUInt64 read = decoder.Stream(&buffer, 10, position, chunk);
            Expect(read == chunk, "a chunk is read in full", static_cast<int>(position));
            Expect(Difference(loaded, position, buffer, 10, read) < 1e-6, "a chunk is the same as in the loaded file", static_cast<int>(position));
        }

        Expect(decoder.Stream(&buffer, 0, kFrames - 100, chunk) == 100, "the last chunk stops at the end", static_cast<int>(chunk));
        Expect(decoder.Stream(&buffer, 0, kFrames + 100, chunk) == 0, "there is nothing after the end", static_cast<int>(chunk));
        Expect(decoder.Stream(&buffer, 0, 0, chunk) == chunk, "the decoder still works after that", static_cast<int>(chunk));

        Expect(decoder.Seek(500), "seeking alone works", static_cast<int>(chunk));
        Expect(decoder.Stream(&buffer, 0, 500, chunk) == chunk, "streaming works after seeking", static_cast<int>(chunk));
        Expect(Difference(loaded, 500, buffer, 0, chunk) < 1e-6, "streaming is right after seeking", static_cast<int>(chunk));
    }
} // namespace

int main()
{
    MemoryManager::Initialize();

    {
        FlacCodec codec;

        for (const AmUInt16 bits : { 16, 24, 32 })
        {
            const char* path = "test_streaming.flac";
            AudioBuffer source = MakeTones(2);
            Expect(Encode(codec, path, source, bits), "the file is encoded", bits);

            auto decoder = codec.CreateDecoder();
            Expect(decoder->Open(std::make_shared<DiskFile>(path, eFileOpenMode_Read)), "the file is opened", bits);

            // FLAC is lossless: only the rounding to the bit depth of the file remains.
            AudioBuffer loaded(kFrames, 2);
            Expect(decoder->Load(&loaded) == kFrames, "the file is loaded in full", bits);
            Expect(Difference(source, 0, loaded, 0, kFrames) <= (bits == 16 ? 1.0 / 32768 : 1.0 / 8388608), "the level is kept", bits);

            TestStreaming(*decoder, loaded, 1024);
            TestStreaming(*decoder, loaded, 9000);
            decoder->Close();
        }
    }

    std::cout << (gFailures == 0 ? "All the checks passed" : "Some checks failed") << std::endl;

    MemoryManager::Deinitialize();
    return gFailures == 0 ? 0 : 1;
}
