/*
 * Understudy - emulation of the 1982 BOSS OC-2 Octave.
 * DPF plugin wrapper around the faust-generated DSP class.
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "DistrhoPlugin.hpp"

#include <algorithm>
#include <cstring>
#include <vector>

// Faust/dsp2cc generated DSP (binds controls by PortIndex)
#include "../../src/us_glue.h"
#include "../../src/understudy.h"
#include "../../src/understudy.cc"

// Preset table and parameter defaults, generated from presets/understudy.json
#include "Presets.hpp"

START_NAMESPACE_DISTRHO

// --------------------------------------------------------------------
// Presets come from presets/understudy.json via Presets.hpp (make presets).
// DPF exports them to LV2 manifest/presets.ttl and to VST3/CLAP.
static_assert(preset_data::kParamCount == static_cast<unsigned>(kParamBypass),
              "presets/understudy.json parameter list does not match DistrhoPluginInfo.h");

// --------------------------------------------------------------------

class PluginUnderstudy : public Plugin
{
public:
    PluginUnderstudy()
        : Plugin(kParamCount, preset_data::kCount, 0),
          fDsp(understudy::plugin())
    {
        for (uint32_t i = 0; i < kParamBypass; ++i)
            fParams[i] = preset_data::kDefaults.value[i];
        fParams[kParamBypass] = 0.0f;

        for (uint32_t i = 0; i < kParamBypass; ++i)
            fDsp->connect_ports(i, &fParams[i], fDsp);

        fDsp->set_samplerate(static_cast<uint32_t>(getSampleRate()), fDsp);
        fDry.resize(getBufferSize());
        fFadeStep = 1.0f / (0.010f * static_cast<float>(getSampleRate()));
    }

    ~PluginUnderstudy() override
    {
        if (fDsp->activate_plugin != nullptr)
            fDsp->activate_plugin(false, fDsp);
        fDsp->delete_instance(fDsp);
    }

protected:
    const char* getLabel() const override { return "understudy"; }
    const char* getDescription() const override
    {
        return "Emulation of the 1982 BOSS OC-2 Octave. A 2SK30 JFET input buffer "
               "feeds a 4.7x boost stage and two CMOS flip-flop octave dividers: each "
               "flip-flop turns a JFET on and off every second (and every fourth) input "
               "cycle, switching a differential amplifier between +0.497 and -0.574 so "
               "the boosted signal itself becomes the octave - not a synthetic square "
               "wave. Two 22k/22n and 22k/47n lowpass filters tame the switching, a "
               "three-pot passive mixer sums OCT 2, DIRECT LEVEL and OCT 1, and an "
               "emitter follower drives the output. The dividers are clocked by the "
               "pedal's band-limited, peak-held comparator chain, so tracking is "
               "monophonic and glitches on chords and low notes like the original.";
    }
    const char* getMaker() const override { return "Dataforte"; }
    const char* getHomePage() const override { return "https://github.com/dataforte-audio/understudy"; }
    const char* getLicense() const override { return "GPL-2.0-or-later"; }
    uint32_t getVersion() const override { return d_version(0, 9, 0); }
    int64_t getUniqueId() const override { return d_cconst('U', 'n', 'S', 't'); }

    void initAudioPort(const bool input, const uint32_t, AudioPort& port) override
    {
        port.groupId = kPortGroupMono;
        Plugin::initAudioPort(input, 0, port);
        port.symbol = input ? "in" : "out";
        port.name   = input ? "In" : "Out";
    }

    void initParameter(const uint32_t index, Parameter& p) override
    {
        p.hints = kParameterIsAutomatable;
        p.ranges.min = 0.0f;
        p.ranges.max = 10.0f;

        switch (index)
        {
        case kParamOct2:
            p.name = "OCT 2"; p.symbol = "oct2";
            p.ranges.def = preset_data::kDefaults.value[kParamOct2];
            break;
        case kParamDirect:
            p.name = "DIRECT"; p.symbol = "direct";
            p.ranges.def = preset_data::kDefaults.value[kParamDirect];
            break;
        case kParamOct1:
            p.name = "OCT 1"; p.symbol = "oct1";
            p.ranges.def = preset_data::kDefaults.value[kParamOct1];
            break;
        case kParamBypass:
            p.initDesignation(kParameterDesignationBypass);
            break;
        }
    }

    void initProgramName(const uint32_t index, String& name) override
    {
        if (index < preset_data::kCount)
            name = preset_data::kEntries[index].name;
    }

    void loadProgram(const uint32_t index) override
    {
        if (index >= preset_data::kCount)
            return;
        for (uint32_t i = 0; i < kParamBypass; ++i)
            fParams[i] = preset_data::kEntries[index].value[i];
    }

    float getParameterValue(const uint32_t index) const override
    {
        return index < kParamCount ? fParams[index] : 0.0f;
    }

    void setParameterValue(const uint32_t index, const float value) override
    {
        if (index < kParamCount)
            fParams[index] = value;
    }

    void activate() override
    {
        if (fDsp->activate_plugin != nullptr)
            fDsp->activate_plugin(true, fDsp);
        fWet = fParams[kParamBypass] > 0.5f ? 0.0f : 1.0f;
    }

    void deactivate() override
    {
        if (fDsp->activate_plugin != nullptr)
            fDsp->activate_plugin(false, fDsp);
    }

    void bufferSizeChanged(const uint32_t newBufferSize) override
    {
        fDry.resize(newBufferSize);
    }

    void sampleRateChanged(const double newSampleRate) override
    {
        fDsp->set_samplerate(static_cast<uint32_t>(newSampleRate), fDsp);
        fFadeStep = 1.0f / (0.010f * static_cast<float>(newSampleRate));
    }

    void run(const float** inputs, float** outputs, const uint32_t frames) override
    {
        AVOIDDENORMALS();

        const float* const in = inputs[0];
        float* const out = outputs[0];
        if (frames == 0)
            return;

        const float target = fParams[kParamBypass] > 0.5f ? 0.0f : 1.0f;
        const bool fading = fWet != target;

        // keep the DSP running while bypassed so that re-engaging is seamless
        if (fading || target == 0.0f)
            std::memcpy(fDry.data(), in, sizeof(float) * frames);

        fDsp->mono_audio(static_cast<int>(frames),
                         const_cast<float*>(in), out, fDsp);

        if (!fading && target == 1.0f)
            return;
        if (!fading)
        {
            std::memcpy(out, fDry.data(), sizeof(float) * frames);
            return;
        }
        for (uint32_t i = 0; i < frames; ++i)
        {
            if (fWet < target)
                fWet = std::min(target, fWet + fFadeStep);
            else if (fWet > target)
                fWet = std::max(target, fWet - fFadeStep);
            out[i] = fDry[i] + fWet * (out[i] - fDry[i]);
        }
    }

private:
    PluginLV2* const fDsp;
    float fParams[kParamCount];
    std::vector<float> fDry;
    float fWet = 1.0f;
    float fFadeStep = 0.002f;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginUnderstudy)
};

Plugin* createPlugin()
{
    return new PluginUnderstudy();
}

END_NAMESPACE_DISTRHO
