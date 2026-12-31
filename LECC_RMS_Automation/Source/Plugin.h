#pragma once
#include <JuceHeader.h>
#include "Analyzer.h"

struct LeccProcessor : juce::AudioProcessor
{
    LeccProcessor() : AudioProcessor (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo())
                                                      .withOutput ("Out", juce::AudioChannelSet::stereo()))
    {
        addParameter (target = new juce::AudioParameterFloat (juce::ParameterID { "target", 1 }, "RMS Objetivo", -30.0f, -6.0f, -15.0f));
        addParameter (sens = new juce::AudioParameterFloat (juce::ParameterID { "sens", 1 }, "Sensibilidad", 0.0f, 100.0f, 50.0f));
    }
    void prepareToPlay (double sr, int) override { data.prepare (sr); }
    void releaseResources() override { playing = false; }
    bool isBusesLayoutSupported (const BusesLayout& b) const override { return b.getMainInputChannelSet() == b.getMainOutputChannelSet(); }

    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override    // el audio no se toca
    {
        bool isPlaying = false; long long t = -1;
        if (auto* head = getPlayHead())
            if (auto p = head->getPosition())
            {
                isPlaying = p->getIsPlaying();
                if (auto s = p->getTimeInSamples()) t = *s;
                if (auto v = p->getBpm()) bpm = *v;
            }
        playing = isPlaying;
        const int ch = b.getNumChannels();
        if (! isPlaying || t < 0 || ch == 0) return;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            float m = 0, pw = 0;
            for (int c = 0; c < ch; ++c) { const float x = b.getSample (c, i); m += x; pw += x * x; }
            data.push (m / (float) ch, pw / (float) ch, t + i);
        }
    }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "LECC RMS Automation"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& d) override
    {
        juce::MemoryOutputStream o (d, false); o.writeFloat (target->get()); o.writeFloat (sens->get());
    }
    void setStateInformation (const void* p, int n) override
    {
        if (n < 8) return;
        juce::MemoryInputStream in (p, (size_t) n, false); *target = in.readFloat(); *sens = in.readFloat();
    }

    Analyzer data;
    juce::AudioParameterFloat* target; juce::AudioParameterFloat* sens;
    std::atomic<bool> playing { false };
    std::atomic<double> bpm { 120.0 };
};
