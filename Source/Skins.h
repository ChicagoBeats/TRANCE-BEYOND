// Generated from the measured 1672 x 941 artwork. Controls with no equivalent in the engine stay artwork only.
#pragma once
namespace skins {
struct Knob   { const char* id; float cx, cy, r; };
struct Fader  { const char* id; float cx, top, bottom, halfW; };
struct Toggle { const char* id; float cx, cy, r; };
struct Box    { float x, y, w, h; };
struct Skin {
    const char* name;
    const Knob* knobs; int nKnobs;
    const Fader* faders; int nFaders;
    const Toggle* toggles; int nToggles;
    Box prev, next;              // preset arrows (w = 0: none)
    Box nameBox; int nameStyle;  // preset-name cover (w = 0: none); 0 = centred, 1 = left + subtitle
    Box extraCover;              // covers baked drop-downs that the Options bar replaces (w = 0: none)
    Box keys; int whiteKeys;
};

inline constexpr Knob k1Knobs[] = {{"f1drive",82.0f,271.0f,24.0f},{"lfoDepth",1127.0f,390.0f,22.0f},{"lfoRate",1210.0f,390.0f,22.0f},{"reverb",1051.f,199.f,22.f},{"dlyFeed",1318.f,281.f,22.f}};
inline constexpr Fader k1Faders[] = {{"atk",73.0f,466.0f,588.0f,16.0f},{"dec",133.0f,466.0f,588.0f,16.0f},{"sus",191.0f,466.0f,588.0f,16.0f},{"rel",250.0f,466.0f,588.0f,16.0f},{"f1env",613.0f,466.0f,588.0f,16.0f},{"vol",395.0f,153.0f,297.0f,16.0f},{"f1cut",483.0f,153.0f,297.0f,16.0f},{"f1res",540.0f,153.0f,297.0f,16.0f},{"detune",1085.0f,470.0f,596.0f,16.0f},{"f2cut",1227.0f,470.0f,596.0f,16.0f},{"rvSize",1111.f,170.f,325.f,16.f},{"rvWidth",1172.f,170.f,325.f,16.f},{"chMix",1085.f,460.f,610.f,16.f}};
inline constexpr Toggle k1Toggles[] = {{"",0.f,0.f,0.f}};
inline constexpr Knob k2Knobs[] = {{"f1env",271.0f,232.0f,30.0f},{"f1cut",143.0f,347.0f,30.0f},{"f1res",287.0f,347.0f,28.0f},{"atk",92.0f,619.0f,28.0f},{"dec",178.0f,619.0f,28.0f},{"sus",264.0f,619.0f,28.0f},{"rel",350.0f,619.0f,28.0f},{"f2cut",1540.0f,232.0f,32.0f},{"f2res",1403.0f,343.0f,30.0f},{"vol",1536.0f,808.0f,40.0f},{"vol",1563.0f,55.0f,28.0f},{"pan",249.f,523.f,34.f},{"f1drive",1544.f,345.f,30.f},{"dlyTime",1372.f,488.f,28.f},{"dlyFeed",1471.f,488.f,28.f},{"dlyMix",1569.f,488.f,28.f},{"rvSize",1472.f,620.f,28.f},{"reverb",1569.f,620.f,28.f},{"glide",1266.f,714.f,16.f}};
inline constexpr Fader k2Faders[] = {{"",0.f,0.f,0.f,0.f}};
inline constexpr Toggle k2Toggles[] = {{"f1On",124.0f,228.0f,18.0f},{"f2On",1391.0f,228.0f,18.0f}};
inline constexpr Knob k3Knobs[] = {{"vol",563.0f,210.0f,38.0f},{"fine",1109.0f,210.0f,38.0f},{"subOct",1109.0f,320.0f,38.0f},{"f1res",370.0f,490.0f,38.0f},{"f1cut",370.0f,590.0f,38.0f},{"lfoRate",1303.0f,490.0f,38.0f},{"lfoDepth",1303.0f,590.0f,38.0f},{"spread",563.f,323.f,36.f},{"reverb",241.f,211.f,52.f},{"rvSize",135.f,312.f,34.f},{"rvWidth",358.f,312.f,34.f},{"chMix",1413.f,211.f,52.f},{"chWidth",1317.f,312.f,34.f},{"chRate",1538.f,312.f,34.f},{"phMix",127.f,492.f,30.f},{"phFreq",127.f,585.f,30.f},{"phFeed",127.f,679.f,30.f},{"dlyMix",1544.f,492.f,30.f},{"dlyTime",1544.f,585.f,30.f},{"dlyFeed",1544.f,679.f,30.f}};
inline constexpr Fader k3Faders[] = {{"atk",692.0f,167.0f,333.0f,18.0f},{"dec",790.0f,167.0f,333.0f,18.0f},{"sus",888.0f,167.0f,333.0f,18.0f},{"rel",986.0f,167.0f,333.0f,18.0f}};
inline constexpr Toggle k3Toggles[] = {{"f1On",306.0f,427.0f,15.0f},{"rvOn",155.f,121.f,17.f},{"chOn",1329.f,121.f,17.f},{"phOn",60.f,428.f,17.f},{"dlyOn",1489.f,428.f,17.f}};
inline constexpr Knob k4Knobs[] = {{"vol",571.0f,213.0f,38.0f},{"fine",1104.0f,213.0f,38.0f},{"subOct",1104.0f,336.0f,38.0f},{"f1res",381.0f,510.0f,38.0f},{"f1cut",381.0f,613.0f,38.0f},{"lfoRate",1310.0f,515.0f,38.0f},{"lfoDepth",1310.0f,617.0f,38.0f},{"spread",569.f,333.f,36.f},{"reverb",249.f,232.f,52.f},{"rvSize",129.f,331.f,34.f},{"rvWidth",376.f,331.f,34.f},{"chMix",1425.f,232.f,52.f},{"chWidth",1296.f,331.f,34.f},{"chRate",1548.f,331.f,34.f},{"phMix",139.f,510.f,30.f},{"phFreq",139.f,609.f,30.f},{"phFeed",143.f,704.f,30.f},{"dlyMix",1540.f,510.f,30.f},{"dlyTime",1540.f,609.f,30.f},{"dlyFeed",1540.f,704.f,30.f}};
inline constexpr Fader k4Faders[] = {{"atk",700.0f,175.0f,370.0f,18.0f},{"dec",796.0f,175.0f,370.0f,18.0f},{"sus",889.0f,175.0f,370.0f,18.0f},{"rel",985.0f,175.0f,370.0f,18.0f}};
inline constexpr Toggle k4Toggles[] = {{"f1On",313.0f,444.0f,15.0f},{"rvOn",129.f,122.f,17.f},{"chOn",1313.f,122.f,17.f},{"phOn",70.f,447.f,17.f},{"dlyOn",1463.f,447.f,17.f}};
inline constexpr Knob k5Knobs[] = {{"vol",1514.0f,50.0f,26.0f},{"vol",1558.0f,696.0f,32.0f},{"atk",118.0f,441.0f,30.0f},{"dec",242.0f,441.0f,30.0f},{"sus",366.0f,441.0f,30.0f},{"rel",489.0f,441.0f,30.0f},{"lfoRate",668.0f,441.0f,30.0f},{"lfoDepth",790.0f,441.0f,30.0f},{"subOct",364.0f,553.0f,24.0f},{"fine",628.0f,553.0f,24.0f},{"detune",1233.0f,553.0f,24.0f},{"spread",1367.0f,553.0f,24.0f},{"unison",1488.0f,553.0f,24.0f},{"f1cut",508.0f,697.0f,36.0f},{"f1res",636.0f,697.0f,36.0f},{"f1drive",497.0f,782.0f,22.0f},{"f1env",573.0f,782.0f,22.0f},{"f2cut",1253.0f,697.0f,36.0f},{"f2res",1387.0f,697.0f,36.0f}};
inline constexpr Fader k5Faders[] = {{"",0.f,0.f,0.f,0.f}};
inline constexpr Toggle k5Toggles[] = {{"subOn",45.0f,526.0f,15.0f},{"f1On",45.0f,635.0f,15.0f},{"f2On",746.0f,635.0f,15.0f}};
inline constexpr Knob k6Knobs[] = {{"fine",127.0f,255.0f,40.0f},{"wave",87.0f,468.0f,28.0f},{"unison",170.0f,468.0f,28.0f},{"subOct",67.0f,683.0f,20.0f},{"f1res",277.0f,634.0f,22.0f},{"f1cut",365.0f,634.0f,22.0f},{"f2res",473.0f,634.0f,22.0f},{"f2cut",562.0f,634.0f,22.0f},{"f1cut",1313.0f,265.0f,55.0f},{"lfoRate",1368.0f,368.0f,24.0f},{"detune",1148.0f,692.0f,30.0f},{"spread",1245.0f,692.0f,30.0f},{"unison",1340.0f,692.0f,30.0f},{"vol",1560.0f,707.0f,32.0f},{"vol",1583.0f,55.0f,30.0f}};
inline constexpr Fader k6Faders[] = {{"atk",1469.0f,205.0f,347.0f,16.0f},{"dec",1516.0f,205.0f,347.0f,16.0f},{"sus",1565.0f,205.0f,347.0f,16.0f},{"rel",1612.0f,205.0f,347.0f,16.0f}};
inline constexpr Toggle k6Toggles[] = {{"subOn",55.0f,582.0f,13.0f},{"f1On",253.0f,582.0f,13.0f},{"f2On",449.0f,582.0f,13.0f}};
inline constexpr Skin kSkins[] = {
  { "Silver", k1Knobs, 5, k1Faders, 13, k1Toggles, 0,
    {0.0f,0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f,0.0f},
    {0.0f,0.0f,0.0f,0.0f}, 0,
    {0.0f,0.0f,0.0f,0.0f},
    {455.0f,678.0f,1195.0f,207.0f}, 35 },
  { "Browser", k2Knobs, 19, k2Faders, 0, k2Toggles, 2,
    {405.0f,57.0f,36.0f,36.0f}, {460.0f,57.0f,36.0f,36.0f},
    {140.0f,38.0f,235.0f,38.0f}, 0,
    {0.0f,0.0f,0.0f,0.0f},
    {262.0f,752.0f,1226.0f,160.0f}, 35 },
  { "CustomTone", k3Knobs, 20, k3Faders, 4, k3Toggles, 5,
    {636.0f,43.0f,36.0f,36.0f}, {989.0f,43.0f,36.0f,36.0f},
    {670.0f,24.0f,290.0f,40.0f}, 0,
    {0.0f,0.0f,0.0f,0.0f},
    {135.0f,775.0f,1410.0f,140.0f}, 41 },
  { "Studio", k4Knobs, 20, k4Faders, 4, k4Toggles, 5,
    {688.0f,45.0f,36.0f,36.0f}, {1043.0f,45.0f,36.0f,36.0f},
    {712.0f,26.0f,300.0f,40.0f}, 0,
    {0.0f,0.0f,0.0f,0.0f},
    {288.0f,790.0f,1344.0f,128.0f}, 42 },
  { "Motion", k5Knobs, 19, k5Faders, 0, k5Toggles, 3,
    {98.0f,50.0f,36.0f,32.0f}, {433.0f,50.0f,36.0f,32.0f},
    {120.0f,24.0f,265.0f,50.0f}, 1,
    {1020.0f,14.0f,330.0f,66.0f},
    {230.0f,840.0f,1416.0f,88.0f}, 43 },
  { "Traveler", k6Knobs, 15, k6Faders, 4, k6Toggles, 3,
    {97.0f,58.0f,36.0f,36.0f}, {481.0f,58.0f,36.0f,36.0f},
    {135.0f,30.0f,265.0f,62.0f}, 1,
    {0.0f,0.0f,0.0f,0.0f},
    {285.0f,800.0f,1275.0f,118.0f}, 38 },
};
inline constexpr int kNumSkins = 6;
}  // namespace skins
