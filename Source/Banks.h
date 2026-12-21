// JUCE-free preset banks: Factory, Trinity (500 authored sounds), and four generated banks.
// Bank -> category -> preset, so the editor can browse, search and step through all of them.
#pragma once
#include <cmath>
#include "ClassicUniverse.h"
#include "OldBanks.h"
#include "MoreBanks.h"
#include "Presets.h"
#include "TrinityBank.h"
#include <string>
#include <vector>
#include <cstdint>
#include <cstdlib>

namespace tr
{
struct Ref { int bank = 0, cat = 0, idx = 0; };
inline bool operator== (const Ref& a, const Ref& b) { return a.bank == b.bank && a.cat == b.cat && a.idx == b.idx; }

enum BankId { bFactory, bTrinity, bZensphere, bTranquillity, bSpace, bFantasy, bUniverse, bNexus, bZen, bTranq, bSpc, bPalace, bRnb, bAtmos, bBeau, bTriVar, bBlend, kNumBanks };
inline constexpr int kGenPerCategory = 100;
inline constexpr int kNumRoles = 8;
inline constexpr const char* kRoleNames[kNumRoles] = { "Pads", "Leads", "Basses", "Plucks", "Keys", "Bells", "Arps", "Textures" };

inline const char* bankName (int b)
{
    static const char* n[kNumBanks] = { "Factory", "Trinity (500 authored)", "Zensphere Native", "Tranquillity Native", "Space Native", "Fantasy Native", "Original Fantasy", "Classic", "Zensphere", "Tranquillity", "Space", "PALACE", "True R&B", "Atmos", "Beautiful", "Trinity Variations", "Fantasy x Tranquillity" };
    return n[b < 0 ? 0 : b >= kNumBanks ? kNumBanks - 1 : b];
}
inline bool isGenerated (int b) { return b >= bZensphere; }

// ---- Trinity layout: rows are grouped by department -------------------------------------------
struct TriIndex { std::vector<int> first, count; };
inline const TriIndex& triIndex()
{
    static const TriIndex t = [] {
        TriIndex x; x.first.assign (kTriDepts, 0); x.count.assign (kTriDepts, 0);
        for (int i = kTriCount - 1; i >= 0; --i) { x.first[(size_t) kTri[i].dept] = i; }
        for (int i = 0; i < kTriCount; ++i) ++x.count[(size_t) kTri[i].dept];
        return x;
    }();
    return t;
}

inline const char* const kNexus[9] = { "Bass", "Lead", "Pad", "Pluck", "Keys", "Arp", "Sequence", "FX", "Synth" };
inline const old::Cat& oldCat (int b, int c) { return b == bZen ? old::kZen[c] : b == bTranq ? old::kTranq[c] : b == bSpc ? old::kSpace[c] : old::kPalace[c]; }

inline const more::Fam& moreFam (int b, int c) { return b == bRnb ? more::kRnb[c] : b == bAtmos ? more::kAtmos[c] : more::kBeau[c]; }

inline int numCategories (int b)
{
    if (b == bRnb) return 16;
    if (b == bAtmos) return 10;
    if (b == bBeau) return 6;
    if (b == bTriVar) return 20;
    if (b == bBlend) return fp::numCats();
    if (b == bNexus) return 9;
    if (b == bPalace) return 120;
    if (b >= bZen) return 240;
    if (b == bUniverse) return fp::numCats();
    if (b == bFactory) return 1;
    if (b == bTrinity) return kTriDepts;
    return kNumRoles;
}
inline std::string categoryName (int b, int c)
{
    if (b == bFactory) return "Factory";
    if (b == bBlend) return fp::catName (c < 0 || c >= fp::numCats() ? 0 : c);
    if (b == bTriVar) return more::kTriDept[c < 0 || c >= 20 ? 0 : c];
    if (b >= bRnb) return moreFam (b, c < 0 || c >= numCategories (b) ? 0 : c).name;
    if (b >= bNexus) { const int i = c < 0 || c >= numCategories (b) ? 0 : c; return b == bNexus ? kNexus[i] : oldCat (b, i).name; }
    if (b == bUniverse) return fp::catName (c < 0 || c >= fp::numCats() ? 0 : c);
    if (b == bTrinity) return kTriDeptNames[c < 0 ? 0 : c >= kTriDepts ? kTriDepts - 1 : c];
    return kRoleNames[c < 0 ? 0 : c >= kNumRoles ? kNumRoles - 1 : c];
}
inline int count (int b, int c)
{
    if (b == bNexus) return 10;
    if (b == bRnb || b == bAtmos) return 1000000;
    if (b == bBeau || b == bBlend) return 500000;
    if (b == bTriVar) return 5398250;
    if (b >= bZen) return oldCat (b, c < 0 || c >= numCategories (b) ? 0 : c).size;
    if (b == bUniverse) return (int) fp::PER;
    if (b == bFactory) return (int) presets().size();
    if (b == bTrinity) return triIndex().count[(size_t) (c < 0 ? 0 : c >= kTriDepts ? kTriDepts - 1 : c)];
    return kGenPerCategory;
}
inline int bankTotal (int b) { int n = 0; for (int c = 0; c < numCategories (b); ++c) n += count (b, c); return n; }

// ---- deterministic generator for the four generated banks -------------------------------------
struct Rng
{
    uint32_t s;
    explicit Rng (uint32_t seed) : s (seed * 2654435761u + 0x9e3779b9u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (float) (next() >> 8) * (1.f / 16777216.f); }
    float r (float a, float b) { return a + (b - a) * f(); }
    float lr (float a, float b) { return a * std::pow (b / a, f()); }      // log-uniform
    int   i (int a, int b) { return a + (int) (f() * (float) (b - a + 1)) % (b - a + 1); }
};

inline void generate (int bank, int role, int idx, float* out, std::string* nameOut)
{
    for (int i = 0; i < kNumParams; ++i) out[i] = kSpecs[i].def;
    if (bank == bUniverse)   // same ids and names as the older builds; sound mapped onto this engine
    {
        const auto id = fp::idOf (role, idx);
        const auto o = fp::gen (id);
        const bool bass = role == 1 || (role >= 8 && fp::FAMS[role - 8].bc == 1);
        auto put = [&] (int p, float v) { out[p] = clampParam (p, v); };
        put (pWave, (float) (o.eng == 2 || o.eng == 3 || o.eng == 5 ? 3 : o.eng == 4 || o.eng == 7 ? 2 : o.eng == 6 ? 0 : o.wave));
        put (pUnison, bass ? 1.f : 1.f + std::floor (o.fa * 6.f));
        put (pDetune, o.fb * 1.2f); put (pSpread, o.spread);
        put (pAtk, 0.003f + o.atk * o.atk * 3.f); put (pDec, 0.05f + o.dec * o.dec * 4.f);
        put (pSus, o.sus); put (pRel, 0.05f + o.rel * o.rel * 5.f);
        put (pF1Cut, 150.f * std::pow (110.f, o.fcut)); put (pF1Res, o.res); put (pF1Env, o.fenv);
        put (pF1Drive, o.vin * 0.3f); put (pLfoDepth, o.hum * 0.2f); put (pReverb, o.rv * 0.6f);
        put (pSubOn, bass || o.eng == 5 ? 1.f : 0.f); put (pVol, 0.65f);
        if (nameOut != nullptr) *nameOut = fp::nameOf (id);
        return;
    }
    if (bank == bBlend)
    {
        generate (bUniverse, role, idx, out, nameOut);
        out[pReverb] = clampParam (pReverb, out[pReverb] + 0.12f); out[pSpread] = clampParam (pSpread, out[pSpread] * 1.3f); out[pF1Cut] = clampParam (pF1Cut, out[pF1Cut] * 0.8f);
        if (nameOut != nullptr) *nameOut += " x Tranq";
        return;
    }
    if (bank == bTriVar)   // 25 authored bases per department x combinations of up to three modifiers
    {
        constexpr int N = more::kNumMods, P2 = N * (N - 1) / 2;
        const auto& info = more::kBase[role * 25 + idx % 25];
        int c = idx / 25, want[3] {}, n = 0;
        if (c > 0)
        {
            --c;
            if (c < N) want[n++] = c;
            else if ((c -= N) < P2) { for (int a = 0; a < N - 1; ++a) { const int m = N - 1 - a; if (c < m) { want[n++] = a; want[n++] = a + 1 + c; break; } c -= m; } }
            else { c -= P2; for (int a = 0; a < N - 2 && n == 0; ++a) for (int b = a + 1; b < N - 1; ++b) { const int m = N - 1 - b; if (c < m) { want[n++] = a; want[n++] = b; want[n++] = b + 1 + c; break; } c -= m; } }
        }
        int row = 0;
        for (int i = 0; i < kTriCount; ++i) if (std::string (kTri[i].name) == info.name) { row = i; break; }
        for (int i = 0; i < kNumParams; ++i) out[i] = i > pReverb ? kSpecs[i].def : clampParam (i, kTri[row].v[i]);
        std::string label = info.name; int used[3] { -1, -1, -1 };
        static constexpr int target[7] = { pF1Cut, pF1Res, pF1Env, pAtk, pDec, pSus, pRel };
        for (int k = 0; k < n; ++k)
        {
            int m = want[k];
            for (int t = 0; t < N && (info.skip[m] == '1' || m == used[0] || m == used[1]); ++t) m = (m + 1) % N;
            used[k] = m;
            for (int j = 0; j < 7; ++j) out[target[j]] = clampParam (target[j], out[target[j]] * more::kMods[m].mul[j] + more::kMods[m].add[j]);
            label += (k == 0 ? " - " : " + "); label += more::kMods[m].name;
        }
        if (nameOut != nullptr) *nameOut = label;
        return;
    }
    if (bank >= bRnb)   // deterministic pick inside the old family's parameter ranges
    {
        const auto& f = moreFam (bank, role);
        Rng g ((uint32_t) (bank * 100003 + role * 1009 + idx * 7 + 1));
        float v[10];
        for (int i = 0; i < 10; ++i) v[i] = g.r (f.r[2 * i], f.r[2 * i + 1]);
        auto put = [&] (int p, float x) { out[p] = clampParam (p, x); };
        put (pF1Cut, 150.f * std::pow (110.f, v[0])); put (pF1Res, v[1]); put (pAtk, 0.005f + v[2] * 2.f); put (pDec, 0.05f + v[3] * 3.f);
        put (pSus, v[4]); put (pRel, 0.05f + v[5] * 4.f); put (pF1Env, v[6]); put (pSubOn, v[7] > 0.05f ? 1.f : 0.f);
        put (pReverb, v[9] * 0.6f); put (pWave, (float) f.wave); put (pVol, 0.65f);
        if (nameOut == nullptr) return;
        const auto* words = bank == bRnb ? more::kRnbWords : bank == bAtmos ? more::kAtmosWords : more::kBeauWords;
        *nameOut = std::string (words[idx % 576]) + " " + f.suffix;
        if (idx >= (bank == bBeau ? 1728 : 576)) *nameOut += " #" + std::to_string (idx);
        return;
    }
    if (bank >= bNexus)   // old names; sound built by this engine from the category's role
    {
        static constexpr int nr[9] = { 2, 1, 0, 3, 4, 6, 6, 7, 1 };
        const int flavour = bank == bTranq ? bTranquillity : bank == bSpc ? bSpace : bank == bPalace ? bFantasy : bZensphere;
        generate (flavour, bank == bNexus ? nr[role] : oldCat (bank, role).role, idx + (bank * 1009 + role) * 101, out, nullptr);
        if (nameOut == nullptr) return;
        if (bank == bPalace) *nameOut = std::string (oldCat (bank, role).prefix) + " " + old::kPalaceName[(idx * 1237 + role * 311) % 2000];
        else if (bank != bNexus) *nameOut = std::string (oldCat (bank, role).name) + " #" + std::to_string (idx);
        else
        {
            static const char* pad[10] = { "Dream Pad", "Ethereal Strings", "Future Pad", "Glass Heaven", "Lush Ambient", "Metallic Pad", "Mystic Atmosphere", "Neo Dream", "Space Pad", "Trance Pad" };
            static const char* a[10] = { "Neon", "Glass", "Cosmic", "Velvet", "Chrome", "Lunar", "Ember", "Hyper", "Crystal", "Night" };
            static const char* z[10] = { "Rush", "Bite", "Drive", "Pulse", "Voyage", "Edge", "Bloom", "Signal", "Wave", "Drop" };
            *nameOut = role == 2 ? std::string (pad[idx]) : std::string (a[(role * 3 + idx) % 10]) + " " + kNexus[role] + " " + z[(idx * 7 + role) % 10];
        }
        return;
    }
    Rng g ((uint32_t) (bank * 100003 + role * 1009 + idx * 7 + 1));
    const float bright = bank == bFantasy ? 1.25f : bank == bTranquillity ? 0.55f : bank == bSpace ? 0.9f : 0.75f;
    const float slow   = bank == bTranquillity ? 1.6f : bank == bSpace ? 1.3f : bank == bZensphere ? 1.1f : 0.8f;
    const float wide   = bank == bSpace ? 1.f : bank == bFantasy ? 0.85f : 0.65f;
    const float rev    = bank == bSpace ? 0.4f : bank == bTranquillity ? 0.34f : bank == bZensphere ? 0.28f : 0.22f;
    auto set = [&] (int p, float v) { out[p] = clampParam (p, v); };
    set (pSpread, g.r (0.3f, 1.f) * wide); set (pReverb, g.r (0.6f, 1.2f) * rev);
    set (pLfoRate, g.lr (0.1f, 6.f)); set (pLfoDepth, g.f() < 0.45f ? g.r (0.05f, 0.5f) : 0.f);
    set (pF2On, 0.f);
    switch (role)
    {
        case 0: // pads
            set (pWave, (float) g.i (0, 2) == 1 ? 2.f : (float) g.i (0, 3)); set (pUnison, (float) g.i (3, 7)); set (pDetune, g.r (0.2f, 0.6f));
            set (pAtk, g.r (0.6f, 3.f) * slow); set (pDec, g.r (1.f, 4.f)); set (pSus, g.r (0.55f, 0.9f)); set (pRel, g.r (1.5f, 5.f) * slow);
            set (pF1Cut, g.lr (900.f, 6500.f) * bright); set (pF1Res, g.r (0.05f, 0.35f)); set (pF1Env, g.r (0.f, 0.4f)); set (pVol, 0.6f); break;
        case 1: // leads
            set (pWave, (float) g.i (0, 1)); set (pUnison, (float) g.i (2, 7)); set (pDetune, g.r (0.15f, 0.55f));
            set (pAtk, g.r (0.003f, 0.04f)); set (pDec, g.r (0.2f, 0.9f)); set (pSus, g.r (0.6f, 0.9f)); set (pRel, g.r (0.15f, 0.8f));
            set (pF1Cut, g.lr (3500.f, 12000.f) * bright); set (pF1Res, g.r (0.1f, 0.5f)); set (pF1Env, g.r (0.2f, 0.7f)); break;
        case 2: // basses
            set (pWave, (float) g.i (0, 3)); set (pUnison, (float) g.i (1, 2)); set (pDetune, g.r (0.f, 0.15f)); out[pSpread] = clampParam (pSpread, g.r (0.f, 0.15f));
            set (pAtk, g.r (0.002f, 0.015f)); set (pDec, g.r (0.15f, 0.7f)); set (pSus, g.r (0.5f, 0.95f)); set (pRel, g.r (0.08f, 0.35f));
            set (pF1Cut, g.lr (250.f, 1800.f) * bright); set (pF1Res, g.r (0.1f, 0.5f)); set (pF1Env, g.r (0.2f, 0.8f));
            set (pSubOn, 1.f); set (pSubOct, g.f() < 0.3f ? -2.f : -1.f); set (pReverb, 0.05f); break;
        case 3: // plucks
            set (pWave, (float) g.i (0, 2)); set (pUnison, (float) g.i (2, 5)); set (pDetune, g.r (0.1f, 0.4f));
            set (pAtk, g.r (0.001f, 0.006f)); set (pDec, g.r (0.15f, 0.7f)); set (pSus, 0.f); set (pRel, g.r (0.15f, 0.8f));
            set (pF1Cut, g.lr (1200.f, 7000.f) * bright); set (pF1Res, g.r (0.15f, 0.5f)); set (pF1Env, g.r (0.4f, 0.95f)); break;
        case 4: // keys
            set (pWave, (float) g.i (1, 3)); set (pUnison, (float) g.i (1, 3)); set (pDetune, g.r (0.05f, 0.25f));
            set (pAtk, g.r (0.002f, 0.012f)); set (pDec, g.r (0.6f, 2.5f)); set (pSus, g.r (0.1f, 0.4f)); set (pRel, g.r (0.3f, 1.2f));
            set (pF1Cut, g.lr (1800.f, 6000.f) * bright); set (pF1Res, g.r (0.05f, 0.25f)); set (pF1Env, g.r (0.2f, 0.6f)); break;
        case 5: // bells
            set (pWave, 3.f); set (pUnison, (float) g.i (2, 5)); set (pDetune, g.r (0.1f, 0.45f));
            set (pAtk, g.r (0.001f, 0.004f)); set (pDec, g.r (1.5f, 5.f)); set (pSus, 0.f); set (pRel, g.r (1.5f, 4.f) * slow);
            set (pF1Cut, g.lr (6000.f, 16000.f)); set (pF1Res, g.r (0.f, 0.15f)); set (pF1Env, 0.f); set (pFine, g.r (-12.f, 12.f)); break;
        case 6: // arps
            set (pWave, (float) g.i (0, 1)); set (pUnison, (float) g.i (1, 4)); set (pDetune, g.r (0.1f, 0.35f));
            set (pAtk, g.r (0.001f, 0.01f)); set (pDec, g.r (0.1f, 0.35f)); set (pSus, g.r (0.f, 0.3f)); set (pRel, g.r (0.1f, 0.4f));
            set (pF1Cut, g.lr (1500.f, 8000.f) * bright); set (pF1Res, g.r (0.2f, 0.6f)); set (pF1Env, g.r (0.5f, 1.f)); break;
        default: // textures
            set (pWave, (float) g.i (0, 3)); set (pUnison, (float) g.i (4, 8)); set (pDetune, g.r (0.4f, 1.f));
            set (pAtk, g.r (1.f, 6.f) * slow); set (pDec, g.r (2.f, 6.f)); set (pSus, g.r (0.4f, 0.95f)); set (pRel, g.r (2.f, 7.f) * slow);
            set (pF1Cut, g.lr (400.f, 5000.f) * bright); set (pF1Res, g.r (0.2f, 0.7f)); set (pF1Env, g.r (-0.2f, 0.6f)); set (pLfoDepth, g.r (0.2f, 0.7f)); set (pVol, 0.55f); break;
    }
    if (out[pF1Env] < 0.f) out[pF1Env] = 0.f;
    if (nameOut)
    {
        static const char* adj[32] = { "Amber","Aurora","Bright","Calm","Crystal","Deep","Distant","Drifting","Ember","Frozen","Glass","Golden","Hollow","Indigo","Lunar","Misty",
                                       "Neon","Opal","Pale","Quiet","Radiant","Silent","Silk","Solar","Stellar","Tidal","Velvet","Warm","Wide","Wild","Xenon","Zen" };
        static const char* noun[kNumRoles][8] = {
            { "Dawn","Drift","Haven","Horizon","Lagoon","Mist","Sky","Tide" },     { "Arc","Beam","Blade","Flare","Rise","Signal","Soar","Surge" },
            { "Anchor","Core","Depth","Foundation","Pulse","Root","Rumble","Sub" }, { "Drop","Flick","Pearl","Pick","Spark","Tick","Touch","Tap" },
            { "Felt","Glow","Hammer","Reed","Spring","Tine","Velvet","Wurl" },     { "Chime","Crystal","Glint","Gong","Mallet","Shimmer","Star","Toll" },
            { "Cascade","Climb","Loop","Orbit","Run","Spiral","Stream","Weave" },  { "Cloud","Field","Fog","Grain","Murmur","Sheet","Veil","Wash" } };
        Rng n ((uint32_t) (bank * 7919 + role * 131 + idx + 99));
        *nameOut = std::string (adj[n.i (0, 31)]) + " " + noun[role][n.i (0, 7)] + " " + std::to_string (idx + 1);
    }
}

// ---- unified access ----------------------------------------------------------------------------
inline Ref clampRef (Ref r)
{
    if (r.bank < 0 || r.bank >= kNumBanks) r.bank = 0;
    if (r.cat < 0 || r.cat >= numCategories (r.bank)) r.cat = 0;
    if (r.idx < 0 || r.idx >= count (r.bank, r.cat)) r.idx = 0;
    return r;
}
inline std::string presetName (Ref r)
{
    r = clampRef (r);
    if (r.bank == bFactory) return presets()[(size_t) r.idx].name;
    if (r.bank == bTrinity) return kTri[triIndex().first[(size_t) r.cat] + r.idx].name;
    std::string n; float tmp[kNumParams]; generate (r.bank, r.cat, r.idx, tmp, &n); return n;
}
// Writes kNumParams plain values. Quality is left at its default - the caller never applies it.
inline void presetValues (Ref r, float* out)
{
    r = clampRef (r);
    if (r.bank == bFactory) { presetTargets (presets()[(size_t) r.idx], out); return; }
    if (r.bank == bTrinity)
    {
        const auto& row = kTri[triIndex().first[(size_t) r.cat] + r.idx];
        for (int i = 0; i < kNumParams; ++i) out[i] = i > pReverb ? kSpecs[i].def : clampParam (i, row.v[i]);   // FX settings are not stored in the bank
        return;
    }
    generate (r.bank, r.cat, r.idx, out, nullptr);
}
// Step through a bank in order (crossing categories, wrapping at the ends).
inline Ref step (Ref r, int dir)
{
    r = clampRef (r);
    r.idx += dir;
    while (r.idx < 0)                       { r.cat = (r.cat - 1 + numCategories (r.bank)) % numCategories (r.bank); r.idx += count (r.bank, r.cat); }
    while (r.idx >= count (r.bank, r.cat))  { r.idx -= count (r.bank, r.cat); r.cat = (r.cat + 1) % numCategories (r.bank); }
    return r;
}
inline std::string refId (Ref r) { return std::to_string (r.bank) + ":" + std::to_string (r.cat) + ":" + std::to_string (r.idx); }
inline bool parseRef (const std::string& s, Ref& r)
{
    int a, b, c; if (std::sscanf (s.c_str(), "%d:%d:%d", &a, &b, &c) != 3) return false;
    Ref t { a, b, c }; if (! (clampRef (t) == t)) return false; r = t; return true;
}
} // namespace tr
