#include "DeviceArt.h"

namespace art
{
static const Look looks[dev::numDevices]
{
    { "TUBE RADIO",    "1938", "TUNING",    0xffffb04a, 0xff4a2b17, 0xff22120a, 0xffe9d9b4, 0xff3a2a1c, true },
    { "MEGAPHONE",     "1968", "SQUEAL",    0xffff4a35, 0xff571713, 0xff2a0a08, 0xfff2efe8, 0xff3d1f1c, true },
    { "TELEPHONE",     "1954", "DIAL TONE", 0xffe0bd78, 0xff29282a, 0xff101011, 0xff1b1a1c, 0xff2f2b25, false },
    { "WALKIE-TALKIE", "1979", "ROGER",     0xffb9e04a, 0xff3b412a, 0xff1a1e12, 0xff22251a, 0xff272c20, false },
    { "GRAMOPHONE",    "1911", "NEEDLE",    0xffe7b650, 0xff4f2118, 0xff230d09, 0xffd3a043, 0xff36231d, true },
    { "MOBILE",        "1994", "GSM BUZZ",  0xffa5ea6b, 0xff2d3742, 0xff13181e, 0xff3d4855, 0xff202a33, false },
    { "INTERCOM",      "1983", "BUZZER",    0xff7cc8ff, 0xff565c62, 0xff2a2d31, 0xffd5dade, 0xff2b3036, true },
    { "STADIUM",       "1966", "CROWD",     0xff86e3d2, 0xff1f4b4a, 0xff0d2222, 0xfff0e4c8, 0xff1f3231, true },
    { "CASSETTE",      "1986", "CHEW",      0xffff7a33, 0xff303136, 0xff141518, 0xffb9bdc4, 0xff2a2623, true },
    { "BLOWN SPEAKER", "1978", "RATTLE",    0xffff9b4a, 0xff3a2418, 0xff170d08, 0xffd9c7ab, 0xff241812, true },
};
const Look& look (int d) { return looks[juce::jlimit (0, (int) dev::numDevices - 1, d)]; }

}
