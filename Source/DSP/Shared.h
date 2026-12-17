#pragma once
#include <atomic>

// Values the processor shares with every voice: the host tempo (for the synced LFOs) and the mod wheel.
struct BPShared
{
    std::atomic<float> bpm { 120.0f };
    std::atomic<float> modWheel { 0.0f };   // 0..1, MIDI CC 1
};
