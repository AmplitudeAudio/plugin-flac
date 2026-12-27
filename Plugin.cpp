// Copyright (c) 2021-present Sparky Studios. All rights reserved.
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

#include <Codec.h>

namespace
{
    std::shared_ptr<FlacCodec> s_codec = nullptr;

    bool Register([[maybe_unused]] const PluginHost* host)
    {
        s_codec = Engine::RegisterExtension<FlacCodec>();
        return true;
    }

    bool Unregister([[maybe_unused]] const PluginHost* host)
    {
        Engine::UnregisterExtension(s_codec);
        return true;
    }

    constexpr PluginDescriptor kDescriptor = {
        .abiVersion = AM_PLUGIN_ABI_VERSION,
        .structSize = sizeof(PluginDescriptor),
        .name = "FLAC Codec",
        .version = "0.5.0",
        .description = "The official Amplitude plugin to encode and decode FLAC audio files.",
        .author = "Sparky Studios",
        .copyright = "Copyright (c) 2021-present Sparky Studios. All rights Reserved.",
        .license = "Apache License, Version 2.0",
        .Register = Register,
        .Unregister = Unregister,
        .GetInterface = nullptr,
    };
} // namespace

AM_DEFINE_PLUGIN(FlacCodec, kDescriptor)
