// Arpeggiator + 16 step sequencer (ported from the HTML prototype). JUCE-free, sample accurate, audio thread
// only apart from the atomic step grid.
#pragma once
#include "TranceEngine.h"
#include <atomic>
#include <algorithm>
#include <climits>

namespace tr
{
struct PerfSettings { bool arpOn = false, arpHold = false, seqOn = false; int rate = 2, pat = 0, oct = 1; float gate = 0.6f, bpm = 120.f; };

class Performer
{
public:
    static constexpr int kSteps = 16;
    std::atomic<int> steps[kSteps];          // note number; -(note + 1) = step off
    std::atomic<int> currentStep { -1 };

    Performer()
    {
        static const int n[8] = { 48, 51, 55, 58, 53, 60, 55, 58 };
        for (int i = 0; i < kSteps; ++i)
        {
            const bool on = i == 0 || i == 3 || i == 6 || i == 8 || i == 10 || i == 12 || i == 14;
            steps[i].store (on ? n[i % 8] : -(n[i % 8] + 1));
        }
    }
    void prepare (double rate, Engine& e) { sr = rate; reset (e); }

    void set (const PerfSettings& s, Engine& e)
    {
        if (cfg.arpOn && ! s.arpOn) { stopArp (e); count = down = 0; }
        if (cfg.arpHold && ! s.arpHold && down == 0) { stopArp (e); count = 0; }
        if (cfg.seqOn && ! s.seqOn) stopSeq (e);
        if (! cfg.seqOn && s.seqOn) { seqPos = 0; seqNext = 0; }
        cfg = s;
    }
    // returns false when the arpeggiator is off, so the caller plays the note itself
    bool noteOn (int note, float velocity)
    {
        if (! cfg.arpOn) return false;
        if (cfg.arpHold && down == 0) count = 0;           // a new chord replaces the latched one
        ++down; vel = velocity;
        if (std::find (held, held + count, note) == held + count && count < 32)
        {
            if (count == 0) { arpIndex = 0; arpNext = 0; }
            held[count++] = note;
        }
        return true;
    }
    bool noteOff (int note, Engine& e, bool latched)
    {
        if (! cfg.arpOn) return false;
        down = std::max (0, down - 1);
        if (! cfg.arpHold && ! latched)
        {
            count = (int) (std::remove (held, held + count, note) - held);
            if (count == 0) stopArp (e);
        }
        return true;
    }
    void releaseLatched (Engine& e) { if (down == 0 && ! cfg.arpHold) { stopArp (e); count = 0; } }
    void reset (Engine& e) { stopArp (e); stopSeq (e); count = down = 0; seqPos = 0; seqNext = 0; arpNext = 0; }

    // Fire everything due now, then say how many samples may be rendered before the next event.
    int process (Engine& e, int maxSamples)
    {
        if (arpNote >= 0 && arpOff <= 0) { e.noteOff (arpNote); arpNote = -1; }
        if (seqNote >= 0 && seqOff <= 0) { e.noteOff (seqNote); seqNote = -1; }
        if (cfg.arpOn && count > 0 && arpNext <= 0) fireArp (e);
        if (cfg.seqOn && seqNext <= 0) fireSeq (e);
        int n = maxSamples;
        if (arpNote >= 0) n = std::min (n, arpOff);
        if (seqNote >= 0) n = std::min (n, seqOff);
        if (cfg.arpOn && count > 0) n = std::min (n, arpNext);
        if (cfg.seqOn) n = std::min (n, seqNext);
        return std::max (n, 1);
    }
    void advance (int n) { arpNext -= n; arpOff -= n; seqNext -= n; seqOff -= n; }

private:
    int samples (int perWhole) const { return std::max (64, (int) (sr * 240.0 / (std::max (cfg.bpm, 40.f) * (float) perWhole))); }
    void stopArp (Engine& e) { if (arpNote >= 0) e.noteOff (arpNote); arpNote = -1; }
    void stopSeq (Engine& e) { if (seqNote >= 0) e.noteOff (seqNote); seqNote = -1; currentStep.store (-1); }
    void fireArp (Engine& e)
    {
        stopArp (e);
        int b[32]; std::copy (held, held + count, b);
        if (cfg.pat != 3) std::sort (b, b + count);                       // 3 = as played
        const int len = count * std::max (1, std::min (cfg.oct, 3)), i = arpIndex++;
        int k = i % len;
        if (cfg.pat == 1) k = len - 1 - k;
        else if (cfg.pat == 2) { const int p = std::max (1, 2 * len - 2), m = i % p; k = m < len ? m : p - m; }
        else if (cfg.pat == 4) k = (int) std::lround ((std::sin ((float) i * 0.55f) + 1.f) * 0.5f * (float) (len - 1));
        k = std::max (0, std::min (k, len - 1));
        arpNote = std::min (127, b[k % count] + 12 * (k / count));
        e.noteOn (arpNote, vel);
        const int rates[4] = { 4, 8, 16, 32 };
        arpNext = samples (rates[std::max (0, std::min (cfg.rate, 3))]);
        arpOff = std::max (32, (int) ((float) arpNext * cfg.gate));
    }
    void fireSeq (Engine& e)
    {
        stopSeq (e);
        const int i = seqPos % kSteps, v = steps[i].load();
        currentStep.store (i); ++seqPos;
        seqNext = samples (16);
        if (v >= 0) { seqNote = std::min (v, 127); seqOff = seqNext * 4 / 5; e.noteOn (seqNote, 0.8f); }
    }
    PerfSettings cfg;
    double sr = 44100.0;
    float vel = 0.8f;
    int held[32] {}, count = 0, down = 0, arpIndex = 0, seqPos = 0;
    int arpNext = 0, arpOff = 0, seqNext = 0, seqOff = 0, arpNote = -1, seqNote = -1;
};
} // namespace tr
