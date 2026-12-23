#include "VertexFactory.h"
#include <fast/resource/type/Vertex.h>
#include <libultraship/libultra/gbi.h>
#include <algorithm>
#include <array>
#include <initializer_list>
#include <span>
#include <string_view>

namespace SM64 {
namespace {

using Position = std::array<int16_t, 3>;

struct VertexCorrection {
    std::string_view resource;
    Position original;
    Position corrected;
};

// These edges meet in world space after adding the model's level-script
// position. Apply the correction to duplicate render vertices as well,
// since each face can have separate texture coordinates and normals.
constexpr VertexCorrection fortressCorrections[] = {
    // Lower slope meets the main fortress at z = 1536 and z = 3840.
    { "07009308", { -255, 282, -1151 }, { -256, 281, -1152 } },
    { "070093F8", { -255, 282, -1151 }, { -256, 281, -1152 } },
    { "070093F8", { 256, 282, -1151 }, { 256, 281, -1152 } },
    { "070093F8", { 256, -281, 1152 }, { 256, -282, 1152 } },
    { "070094E8", { -255, 282, -1151 }, { -256, 281, -1152 } },
    { "070094E8", { 256, 282, -1151 }, { 256, 281, -1152 } },
    { "070094E8", { 256, -281, 1152 }, { 256, -282, 1152 } },
    { "07009808", { -255, 282, -1151 }, { -256, 281, -1152 } },
    { "07009808", { 256, 282, -1151 }, { 256, 281, -1152 } },
    { "07009808", { 256, -281, 1152 }, { 256, -282, 1152 } },

    // The other foot of the ramp meets the landing at (3584, 512, 3840).
    { "07009308", { -255, -281, 1152 }, { -256, -282, 1152 } },
    { "07009308", { 256, -281, 1152 }, { 256, -282, 1152 } },
    { "07009808", { -255, -281, 1152 }, { -256, -282, 1152 } },

    // Match both breakable wall wedges to the fixed brickwork. The level
    // places them at (512, 2176, 2944) and (-1023, 2176, 2944).
    { "0700F0A0", { 184, 384, -378 }, { 184, 384, -379 } },
    { "0700F0A0", { 0, 384, -378 }, { 0, 384, -379 } },
    { "0700F0D0", { 0, -383, 128 }, { 0, -384, 128 } },
    { "0700F0D0", { 0, 384, -378 }, { 0, 384, -379 } },
    { "0700F0D0", { 184, 384, -378 }, { 184, 384, -379 } },
    { "0700F238", { 0, 384, -378 }, { 0, 384, -379 } },
    { "0700F238", { -168, 384, -378 }, { -169, 384, -379 } },
    { "0700F268", { 0, -383, 128 }, { 0, -384, 128 } },
    { "0700F268", { -168, 384, -378 }, { -169, 384, -379 } },
    { "0700F268", { 0, 384, -378 }, { 0, 384, -379 } },

    // Outer path meets the main fortress at x = 4096.
    { "0700B040", { -511, 256, 2048 }, { -512, 256, 2048 } },
    { "0700B040", { -511, 0, 1280 }, { -512, 0, 1280 } },
    { "0700B070", { -511, 0, 2304 }, { -512, 0, 2304 } },
    { "0700B070", { -511, 256, 2304 }, { -512, 256, 2304 } },
    { "0700B070", { -511, 256, 2048 }, { -512, 256, 2048 } },
    { "0700B070", { -511, -255, -2303 }, { -512, -255, -2303 } },
    { "0700B070", { -511, 0, -2303 }, { -512, 0, -2303 } },
    { "0700B1A0", { -511, 0, 1280 }, { -512, 0, 1280 } },
    { "0700B1A0", { -511, 0, -2303 }, { -512, 0, -2303 } },

    // The spawn shelf starts one unit short of the fortress wall at z = 4096.
    { "0700A1F8", { 1536, 102, -767 }, { 1536, 102, -768 } },
    { "0700A1F8", { 1536, -153, -767 }, { 1536, -153, -768 } },
    { "0700A1F8", { -1535, 102, -767 }, { -1535, 102, -768 } },
    { "0700A1F8", { -1535, -153, -767 }, { -1535, -153, -768 } },
    { "0700A358", { 1536, 102, -767 }, { 1536, 102, -768 } },
    { "0700A358", { -1535, 102, -767 }, { -1535, 102, -768 } },
    { "0700AC88", { 1536, 102, -767 }, { 1536, 102, -768 } },
    { "0700AC88", { -1535, 102, -767 }, { -1535, 102, -768 } },

    // The staircase before the Piranha Plant is placed at (2305, 2432, -255).
    // Seat it against the landings and align the positive-z edge at z = 0.
    // The opposite edge is the one on the right when looking uphill.
    // Extend that edge through the brick slope boundary at world z = -511
    // to avoid cracks where the treads meet the unsplit ramp edge.
    { "070056D8", { -204, 77, -255 }, { -204, 77, -257 } },
    { "070056D8", { -256, 102, -255 }, { -257, 102, -257 } },
    { "070056D8", { -256, 102, 256 }, { -257, 102, 255 } },
    { "070056D8", { -256, 128, -255 }, { -257, 128, -257 } },
    { "070056D8", { -256, 128, 256 }, { -257, 128, 255 } },
    { "070056D8", { -204, 102, -255 }, { -204, 102, -257 } },
    { "070056D8", { -204, 102, 256 }, { -204, 102, 255 } },
    { "070056D8", { -153, 77, -255 }, { -153, 77, -257 } },
    { "070056D8", { -153, 77, 256 }, { -153, 77, 255 } },
    { "070056D8", { 204, -127, -255 }, { 204, -128, -257 } },
    { "070056D8", { 204, -127, 256 }, { 204, -128, 255 } },
    { "070056D8", { 255, -127, -255 }, { 255, -128, -257 } },
    { "070056D8", { 255, -127, 256 }, { 255, -128, 255 } },
    { "070057C8", { -204, 77, -255 }, { -204, 77, -257 } },
    { "070057C8", { -204, 77, 256 }, { -204, 77, 255 } },
    { "070057C8", { -204, 102, -255 }, { -204, 102, -257 } },
    { "070057C8", { -204, 102, 256 }, { -204, 102, 255 } },
    { "070057C8", { -153, 51, -255 }, { -153, 51, -257 } },
    { "070057C8", { -153, 51, 256 }, { -153, 51, 255 } },
    { "070057C8", { -153, 77, -255 }, { -153, 77, -257 } },
    { "070057C8", { -153, 77, 256 }, { -153, 77, 255 } },
    { "070057C8", { -102, 26, -255 }, { -102, 26, -257 } },
    { "070057C8", { -102, 26, 256 }, { -102, 26, 255 } },
    { "070057C8", { -102, 51, -255 }, { -102, 51, -257 } },
    { "070057C8", { -102, 51, 256 }, { -102, 51, 255 } },
    { "070058B8", { 0, 0, -255 }, { 0, 0, -257 } },
    { "070058B8", { -153, 51, -255 }, { -153, 51, -257 } },
    { "070058B8", { -153, 51, 256 }, { -153, 51, 255 } },
    { "070058B8", { -102, 26, -255 }, { -102, 26, -257 } },
    { "070058B8", { -102, 26, 256 }, { -102, 26, 255 } },
    { "070058B8", { -102, 51, -255 }, { -102, 51, -257 } },
    { "070058B8", { -102, 51, 256 }, { -102, 51, 255 } },
    { "070058B8", { -51, 0, -255 }, { -51, 0, -257 } },
    { "070058B8", { -51, 0, 256 }, { -51, 0, 255 } },
    { "070058B8", { -51, 26, -255 }, { -51, 26, -257 } },
    { "070058B8", { -51, 26, 256 }, { -51, 26, 255 } },
    { "070058B8", { 0, -25, -255 }, { 0, -25, -257 } },
    { "070058B8", { 0, -25, 256 }, { 0, -25, 255 } },
    { "070059A8", { -51, 0, -255 }, { -51, 0, -257 } },
    { "070059A8", { -51, 0, 256 }, { -51, 0, 255 } },
    { "070059A8", { 0, -25, -255 }, { 0, -25, -257 } },
    { "070059A8", { 0, -25, 256 }, { 0, -25, 255 } },
    { "070059A8", { 0, 0, -255 }, { 0, 0, -257 } },
    { "070059A8", { 0, 0, 256 }, { 0, 0, 255 } },
    { "070059A8", { 51, -50, -255 }, { 51, -50, -257 } },
    { "070059A8", { 51, -50, 256 }, { 51, -50, 255 } },
    { "070059A8", { 51, -25, -255 }, { 51, -25, -257 } },
    { "070059A8", { 51, -25, 256 }, { 51, -25, 255 } },
    { "07005A98", { 51, -50, -255 }, { 51, -50, -257 } },
    { "07005A98", { 51, -50, 256 }, { 51, -50, 255 } },
    { "07005A98", { 102, -76, -255 }, { 102, -76, -257 } },
    { "07005A98", { 102, -76, 256 }, { 102, -76, 255 } },
    { "07005A98", { 102, -50, -255 }, { 102, -50, -257 } },
    { "07005A98", { 102, -50, 256 }, { 102, -50, 255 } },
    { "07005A98", { 153, -101, -255 }, { 153, -101, -257 } },
    { "07005A98", { 153, -101, 256 }, { 153, -101, 255 } },
    { "07005A98", { 153, -76, -255 }, { 153, -76, -257 } },
    { "07005A98", { 153, -76, 256 }, { 153, -76, 255 } },
    { "07005B88", { 102, -76, -255 }, { 102, -76, -257 } },
    { "07005B88", { 153, -101, -255 }, { 153, -101, -257 } },
    { "07005B88", { 153, -101, 256 }, { 153, -101, 255 } },
    { "07005B88", { 153, -76, -255 }, { 153, -76, -257 } },
    { "07005B88", { 153, -76, 256 }, { 153, -76, 255 } },
    { "07005B88", { 204, -127, -255 }, { 204, -128, -257 } },
    { "07005B88", { 204, -127, 256 }, { 204, -128, 255 } },
    { "07005B88", { 204, -101, -255 }, { 204, -101, -257 } },
    { "07005B88", { 204, -101, 256 }, { 204, -101, 255 } },
    { "07005E60", { -256, 128, -255 }, { -257, 128, -257 } },
    { "07005E60", { -256, 128, 256 }, { -257, 128, 255 } },
    { "07005E60", { 255, -127, -255 }, { 255, -128, -257 } },
    { "07005E60", { 255, -127, 256 }, { 255, -128, 255 } },

    // The upper Thwomp stair meets the main mesh at z = -511.
    { "07005F70", { -178, 640, 1280 }, { -179, 640, 1280 } },
    { "07006570", { -178, 640, 1280 }, { -179, 640, 1280 } },

    // Close the stair foot against the landing. The side's lower edge
    // also needs a small overlap where it meets the long, unsplit wall edge.
    { "07006150", { -178, -587, -1279 }, { -179, -589, -1280 } },
    { "07006250", { -178, -587, -1279 }, { -179, -589, -1280 } },
    { "07006250", { 179, -588, -1279 }, { 179, -589, -1280 } },
    { "07006330", { 179, -588, -1279 }, { 179, -589, -1280 } },
    { "07006150", { 179, -267, -810 }, { 179, -269, -810 } },
    { "07006250", { 179, -267, -810 }, { 179, -269, -810 } },
    { "07006330", { 179, -267, -810 }, { 179, -269, -810 } },
    { "07006250", { 179, -271, -620 }, { 179, -273, -620 } },
    { "07006330", { 179, -271, -620 }, { 179, -273, -620 } },
    { "07005F70", { 179, -88, -239 }, { 179, -90, -239 } },
    { "07006150", { 179, -88, -239 }, { 179, -90, -239 } },
    { "07006250", { 179, -88, -239 }, { 179, -90, -239 } },
    { "07006060", { 179, 93, 140 }, { 179, 91, 140 } },
    { "07006150", { 179, 93, 140 }, { 179, 91, 140 } },
    { "07006250", { 179, 93, 140 }, { 179, 91, 140 } },
    { "07006060", { 179, 275, 520 }, { 179, 273, 520 } },
    { "07006150", { 179, 275, 520 }, { 179, 273, 520 } },
    { "07006250", { 179, 275, 520 }, { 179, 273, 520 } },
    { "07005F70", { 179, 458, 900 }, { 179, 456, 900 } },
    { "07006060", { 179, 458, 900 }, { 179, 456, 900 } },
    { "07006150", { 179, 458, 900 }, { 179, 456, 900 } },

    // Two faces of the main mesh meet below the lower Thwomp.
    { "07002E48", { 3226, 1076, -3071 }, { 3226, 1075, -3071 } },
    { "07003668", { 3226, 1076, -3071 }, { 3226, 1075, -3071 } },
};

// Correct known gaps between matching boundary edges.
// Limit fixes to the original resource and position. Nearby vertices in
// other meshes can be deliberately separate, even a single unit apart.
constexpr VertexCorrection levelCorrections[] = {
    { "levels/bitdw/bitdw_seg7_vertex_070024F8", { 102, 717, -304 }, { 102, 717, -305 } },
    { "levels/bitdw/bitdw_seg7_vertex_070025D8", { 102, 819, -304 }, { 102, 819, -305 } },
    { "levels/bitdw/bitdw_seg7_vertex_07002D98", { 466, -1225, -303 }, { 466, -1225, -304 } },
    { "levels/bitdw/bitdw_seg7_vertex_07003D60", { -1074, 102, 52 }, { -1074, 102, 51 } },
    // The Dark World walkway meets the support at world x = -2040.
    // Its taper starts at y = 718 and recedes 300 units over an 807-unit drop.
    // Keep the lower end just inside that slope, including both copies of the tip.
    { "levels/bitdw/bitdw_seg7_vertex_0700AA18", { 1126, 0, 0 }, { 1128, 8, 0 } },
    { "levels/bitdw/bitdw_seg7_vertex_0700AA18", { 1126, 0, 410 }, { 1128, 8, 410 } },
    { "levels/bitdw/bitdw_seg7_vertex_0700AA18", { 1126, 102, 0 }, { 1128, 102, 0 } },
    { "levels/bitdw/bitdw_seg7_vertex_0700AA18", { 1126, 102, 410 }, { 1128, 102, 410 } },
    { "levels/bitdw/bitdw_seg7_vertex_0700AA18", { 1189, -168, 94 }, { 1195, -168, 94 } },
    { "levels/bitdw/bitdw_seg7_vertex_0700AA18", { 1189, -168, 315 }, { 1195, -168, 315 } },
    { "levels/bitdw/bitdw_seg7_vertex_0700AAF8", { 1126, 0, 0 }, { 1128, 8, 0 } },
    { "levels/bitdw/bitdw_seg7_vertex_0700AAF8", { 1126, 0, 410 }, { 1128, 8, 410 } },
    { "levels/bitdw/bitdw_seg7_vertex_0700AAF8", { 1126, 102, 0 }, { 1128, 102, 0 } },
    { "levels/bitdw/bitdw_seg7_vertex_0700AAF8", { 1126, 102, 410 }, { 1128, 102, 410 } },
    // Rainbow Ride outer wall meets the lower deck along three consecutive edges.
    { "levels/rr/rr_seg7_vertex_0700EEA0", { 410, -609, 1741 }, { 410, -613, 1741 } },
    { "levels/rr/rr_seg7_vertex_0700EFA0", { 410, -609, 1741 }, { 410, -613, 1741 } },
    { "levels/rr/rr_seg7_vertex_0700EFA0", { -409, -609, 1741 }, { -409, -613, 1741 } },
    { "levels/rr/rr_seg7_vertex_0700EFA0", { -204, -405, 1741 }, { -204, -409, 1741 } },
    { "levels/rr/rr_seg7_vertex_0700EFA0", { 205, -405, 1741 }, { 205, -409, 1741 } },
    // Both sizes of Tiny-Huge Island share this cliff corner.
    { "levels/thi/thi_seg7_vertex_07003180", { 5632, -511, -4611 }, { 5632, -511, -4607 } },
    { "levels/thi/thi_seg7_vertex_07003270", { 5632, -511, -4611 }, { 5632, -511, -4607 } },
    { "levels/thi/thi_seg7_vertex_07003470", { 5632, -511, -4611 }, { 5632, -511, -4607 } },
    { "levels/bitfs/bitfs_seg7_vertex_07006C58", { 256, -152, -511 }, { 256, -153, -511 } },
    { "levels/bitfs/bitfs_seg7_vertex_07006C58", { 256, -152, 512 }, { 256, -153, 512 } },
    { "levels/bitfs/bitfs_seg7_vertex_07006D58", { -460, 511, 205 }, { -460, 512, 205 } },
    { "levels/bitfs/bitfs_seg7_vertex_07009A60", { -1074, -76, -1022 }, { -1074, -76, -1023 } },
    { "levels/bits/bits_seg7_vertex_07004A00", { 2662, 1485, 716 }, { 2662, 1485, 717 } },
    { "levels/bits/bits_seg7_vertex_0700EA08", { -844, -460, -1944 }, { -844, -460, -1945 } },
    { "levels/bits/bits_seg7_vertex_0700EFC8", { -1202, -460, -1534 }, { -1202, -460, -1535 } },
    { "levels/castle_inside/inside_castle_seg7_vertex_0704E0F8", { -952, 3040, 7334 }, { -952, 3039, 7335 } },
    { "levels/castle_inside/inside_castle_seg7_vertex_0704E1D8", { 543, 3040, 7334 }, { 543, 3039, 7335 } },
    { "levels/ccm/ccm_seg7_vertex_070062B0", { -2024, 2560, -1537 }, { -2024, 2560, -1536 } },
    { "levels/ccm/ccm_seg7_vertex_070072E0", { 5990, -4607, -3076 }, { 5989, -4607, -3076 } },
    { "levels/ccm/ccm_seg7_vertex_07010848", { -1799, 297, 516 }, { -1799, 297, 517 } },
    { "levels/ccm/ccm_seg7_vertex_07010848", { -1799, 553, 516 }, { -1799, 553, 517 } },
    { "levels/ccm/ccm_seg7_vertex_07010848", { -1586, 297, 982 }, { -1586, 297, 983 } },
    { "levels/ccm/ccm_seg7_vertex_07010848", { -1586, 553, 982 }, { -1586, 553, 983 } },
    { "levels/cotmc/cotmc_seg7_vertex_070034A8", { 363, -312, -5488 }, { 363, -311, -5488 } },
    { "levels/rr/rr_seg7_vertex_07003758", { -1381, 1229, -613 }, { -1380, 1229, -613 } },
    { "levels/rr/rr_seg7_vertex_07003758", { -972, 1229, -1433 }, { -971, 1229, -1433 } },
    { "levels/rr/rr_seg7_vertex_07003758", { -972, 1229, -409 }, { -971, 1229, -409 } },
    { "levels/sl/sl_seg7_vertex_07003EF0", { 1379, 2816, -1029 }, { 1379, 2816, -1030 } },
    { "levels/sl/sl_seg7_vertex_07007480", { 2116, 1998, 862 }, { 2116, 1999, 862 } },
    { "levels/ttm/ttm_seg7_vertex_0700D398", { -511, -102, -273 }, { -511, -102, -272 } },
};

// Unwrap the vertical bands around three stone platforms. U is cumulative
// perimeter distance in s10.5, scaled to a whole number of 32-texel tiles
// per loop. Duplicated corner vertices agree modulo one tile at the join.
struct StoneBand {
    std::string_view path;
    size_t count;
    size_t first;
    int16_t top;
    int16_t heightUV;
    std::initializer_list<int16_t> u;
};

constexpr StoneBand stoneBands[] = {
    // Rainbow Ride octagon, 13 tiles.
    { "levels/rr/rr_seg7_vertex_07014970", 15, 8, 379, 253, { 6656, 6656, 4991, 8318, 9983, 9983, 8318 } },
    { "levels/rr/rr_seg7_vertex_07014A60",
      16,
      0,
      379,
      253,
      { 13312, 11647, 11647, 13312, 3327, 1662, 3327, 1662, 6656, 4991, 4991 } },
    { "levels/rr/rr_seg7_vertex_07014B60",
      16,
      5,
      379,
      253,
      { 6656, 8318, 6656, 8318, 0, 1662, 1662, 0, 11647, 9983, 11647 } },
    { "levels/rr/rr_seg7_vertex_07014C60", 7, 0, 379, 253, { 9983, 9983, 11647, 4991, 3327, 3327, 4991 } },
    // Bowser in the Sky octagon, 12 tiles.
    { "levels/bits/bits_seg7_vertex_07012E78",
      14,
      0,
      307,
      486,
      { 1696, 3072, 1696, 9214, 10913, 10913, 7840, 9214, 9214, 9214, 10913, 10913, 12288, 12288 } },
    { "levels/bits/bits_seg7_vertex_07012F58",
      16,
      0,
      307,
      486,
      { 1696, 1696, 0, 0, 1696, 3072, 3072, 6144, 4770, 6144, 7840, 9214, 7840, 7840, 7840, 6144 } },
    { "levels/bits/bits_seg7_vertex_07013058",
      10,
      0,
      307,
      486,
      { 7840, 6144, 6144, 6144, 4770, 4770, 4770, 3072, 3072, 4770 } },
    // Bowser in the Sky winding platform, 16 tiles.
    { "levels/bits/bits_seg7_vertex_070143D8", 14, 11, 205, 267, { 4231, 3108, 4231 } },
    { "levels/bits/bits_seg7_vertex_070144B8",
      15,
      0,
      205,
      267,
      { 13131, 14562, 14562, 13131, 10636, 12068, 12068, 10636, 8106, 6949, 6949, 8106, 5707, 4583, 4583 } },
    { "levels/bits/bits_seg7_vertex_070145A8",
      16,
      0,
      205,
      267,
      { 4231, 3108, 3108, 709, 709, 1865, 1865, 5707, 4583, 5707, 0, 709, 709, 10281, 10281, 9524 } },
    { "levels/bits/bits_seg7_vertex_070146A8",
      14,
      0,
      205,
      267,
      { 10281, 9524, 9524, 15675, 15675, 14918, 14918, 8815, 8815, 8106, 8106, 0, 0, 709 } },
    { "levels/bits/bits_seg7_vertex_07014788",
      15,
      0,
      205,
      267,
      { 13131, 12068, 12068, 14918, 14562, 14562, 14918, 10636, 10281, 10281, 10636, 16384, 15675, 15675, 16384 } },
    { "levels/bits/bits_seg7_vertex_07014878",
      15,
      0,
      205,
      267,
      { 4583, 4231, 4231, 13131, 12068, 13131, 9524, 8815, 8815, 9524, 6949, 5707, 6949, 5707, 4583 } },
    { "levels/bits/bits_seg7_vertex_07014968", 4, 0, 205, 267, { 3108, 1865, 1865, 3108 } },
};

void FixStoneBands(std::string_view path, std::span<Vtx> vertices) {
    for (const auto& band : stoneBands) {
        if (band.path != path || vertices.size() != band.count) {
            continue;
        }
        auto index = band.first;
        for (auto u : band.u) {
            auto& v = vertices[index++].v;
            v.tc[0] = u;
            v.tc[1] = v.ob[1] == band.top ? 0 : band.heightUV;
        }
        return;
    }
}

// The two Dark World platforms project their stone textures from above.
// On vertical faces this samples a single line. Extend the top UVs down
// the wall perpendicular to the existing horizontal texture direction.
void FixDarkWorldWalls(std::string_view id, std::span<Vtx> vertices) {
    // The green winding ramp has separate vertices for the top and underside.
    // Follow Z on the bend and X along the runs, with Y for vertical relief.
    if ((id == "3688" && vertices.size() == 15) || (id == "3778" && vertices.size() == 15) ||
        (id == "3868" && vertices.size() == 16)) {
        const size_t count = id == "3868" ? 8 : 15;
        for (size_t i = 0; i < count; ++i) {
            auto& v = vertices[i].v;
            const bool bend = id == "3688" && i < 12;
            v.tc[0] = (bend ? v.ob[2] : v.ob[0]) * 6 / 5;
            v.tc[1] = -v.ob[1] * 6 / 5;
        }
        return;
    }

    const bool base = id == "6F50" || id == "8480";
    const bool end = id == "7050" || id == "8580";
    const bool side = id == "7210" || id == "7300" || id == "8740" || id == "8830";
    const bool front = id == "7430" || id == "8970";
    const bool lip = id == "7530" || id == "8A70";
    if (!base && !end && !side && !front && !lip) {
        return;
    }
    const size_t expected = lip ? 8 : (side && id != "8830" ? 15 : 16);
    if (vertices.size() != expected) {
        return;
    }

    // Mixed buffers end with horizontal or sloped faces. Leave those intact.
    const size_t walls = end ? 4 : id == "7300" ? 11 : id == "8830" ? 12 : expected;
    // Skip archives that already provide distinct UVs along the vertical axis.
    const auto faces = vertices.first(walls);
    const bool collapsed = std::any_of(faces.begin(), faces.end(), [&](const Vtx& a) {
        return std::any_of(faces.begin(), faces.end(), [&](const Vtx& b) {
            return a.v.ob[0] == b.v.ob[0] && a.v.ob[2] == b.v.ob[2] && a.v.ob[1] != b.v.ob[1] &&
                   a.v.tc[0] == b.v.tc[0] && a.v.tc[1] == b.v.tc[1];
        });
    });
    if (!collapsed) {
        return;
    }
    for (size_t i = 0; i < walls; ++i) {
        auto& vertex = vertices[i];
        const auto& pos = vertex.v.ob;
        auto& uv = vertex.v.tc;
        if (base || end) {
            const int offset = (102 - pos[1]) * 5 / 4;
            uv[0] += offset;
            uv[1] += (end || i >= 12) ? -offset : offset;
        } else {
            const int top = pos[0] <= -818 ? 1126 : 922;
            const int offset = (top - pos[1]) * 5;
            if (side) {
                uv[0] += offset / 2;
                uv[1] -= offset / 2;
            } else {
                uv[1] += offset;
            }
        }
    }
}

} // namespace

std::shared_ptr<Ship::IResource> VertexFactoryV0::ReadResource(std::shared_ptr<Ship::File> file,
                                                               std::shared_ptr<Ship::ResourceInitData> initData) {
    Fast::ResourceFactoryBinaryVertexV0 factory;
    auto resource = factory.ReadResource(file, initData);
    constexpr std::string_view prefix = "levels/wf/wf_seg7_vertex_";
    if (!resource || !initData || initData->IsCustom) {
        return resource;
    }
    const std::string_view path = initData->Path;
    if (!path.starts_with("levels/")) {
        return resource;
    }

    const bool fortress = path.starts_with(prefix);
    const auto name = fortress ? path.substr(prefix.size()) : path;
    const std::span<const VertexCorrection> corrections = fortress
                                                              ? std::span<const VertexCorrection>(fortressCorrections)
                                                              : std::span<const VertexCorrection>(levelCorrections);
    auto vertices = std::static_pointer_cast<Fast::Vertex>(resource);
    constexpr std::string_view darkWorld = "levels/bitdw/bitdw_seg7_vertex_0700";
    if (path.starts_with("levels/rr/") || path.starts_with("levels/bits/")) {
        FixStoneBands(path, vertices->VertexList);
    } else if (path.starts_with(darkWorld)) {
        FixDarkWorldWalls(path.substr(darkWorld.size()), vertices->VertexList);
    } else if (path == "levels/lll/lll_seg7_vertex_07025D70" && vertices->VertexList.size() == 10) {
        // Volcano falling trap. Map the two triangular ends along local Z
        // at the same 10 UV units per world unit as the sloping plate.
        auto& v = vertices->VertexList;
        if (v[2].v.ob[2] == 700 && v[2].v.tc[0] == -2584 && v[5].v.ob[2] == 700 && v[5].v.tc[0] == 3544) {
            v[2].v.tc[0] += 5980;
            v[5].v.tc[0] -= 5980;
        }
    } else if (path == "levels/lll/lll_seg7_vertex_07025C90" && vertices->VertexList.size() == 14) {
        // The 102-unit return on the wooden base spans 332 UV units on
        // the adjoining face. Match that scale instead of sampling just 34.
        auto& v = vertices->VertexList;
        if (v[12].v.tc[1] == 830 && v[13].v.tc[1] == 830 && v[10].v.tc[1] == 864) {
            v[12].v.tc[1] = v[13].v.tc[1] = 532;
        }
    }
    Vtx* first = nullptr;
    const auto count = vertices->GetPointerSize() / sizeof(Vtx);
    for (const auto& correction : corrections) {
        if (correction.resource != name) {
            continue;
        }
        if (first == nullptr) {
            first = vertices->GetPointer();
        }
        for (size_t i = 0; i < count; ++i) {
            auto& vertex = first[i];
            if (std::equal(correction.original.begin(), correction.original.end(), vertex.v.ob)) {
                std::copy(correction.corrected.begin(), correction.corrected.end(), vertex.v.ob);
            }
        }
    }
    return resource;
}

} // namespace SM64
