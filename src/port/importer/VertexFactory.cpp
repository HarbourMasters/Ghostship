#include "VertexFactory.h"
#include <fast/resource/type/Vertex.h>
#include <libultraship/libultra/gbi.h>
#include <algorithm>
#include <array>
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
    // Seat it against the bottom and top landings. Bring its right edge from
    // world z = 1 to the adjacent brick slope at z = 0, on both LODs.
    { "070056D8", { -256, 102, -255 }, { -257, 102, -255 } },
    { "070056D8", { -256, 102, 256 }, { -257, 102, 255 } },
    { "070056D8", { -256, 128, -255 }, { -257, 128, -255 } },
    { "070056D8", { -256, 128, 256 }, { -257, 128, 255 } },
    { "070056D8", { -204, 102, 256 }, { -204, 102, 255 } },
    { "070056D8", { -153, 77, 256 }, { -153, 77, 255 } },
    { "070056D8", { 204, -127, -255 }, { 204, -128, -255 } },
    { "070056D8", { 204, -127, 256 }, { 204, -128, 255 } },
    { "070056D8", { 255, -127, -255 }, { 255, -128, -255 } },
    { "070056D8", { 255, -127, 256 }, { 255, -128, 255 } },
    { "070057C8", { -204, 77, 256 }, { -204, 77, 255 } },
    { "070057C8", { -204, 102, 256 }, { -204, 102, 255 } },
    { "070057C8", { -153, 51, 256 }, { -153, 51, 255 } },
    { "070057C8", { -153, 77, 256 }, { -153, 77, 255 } },
    { "070057C8", { -102, 26, 256 }, { -102, 26, 255 } },
    { "070057C8", { -102, 51, 256 }, { -102, 51, 255 } },
    { "070058B8", { -153, 51, 256 }, { -153, 51, 255 } },
    { "070058B8", { -102, 26, 256 }, { -102, 26, 255 } },
    { "070058B8", { -102, 51, 256 }, { -102, 51, 255 } },
    { "070058B8", { -51, 0, 256 }, { -51, 0, 255 } },
    { "070058B8", { -51, 26, 256 }, { -51, 26, 255 } },
    { "070058B8", { 0, -25, 256 }, { 0, -25, 255 } },
    { "070059A8", { -51, 0, 256 }, { -51, 0, 255 } },
    { "070059A8", { 0, -25, 256 }, { 0, -25, 255 } },
    { "070059A8", { 0, 0, 256 }, { 0, 0, 255 } },
    { "070059A8", { 51, -50, 256 }, { 51, -50, 255 } },
    { "070059A8", { 51, -25, 256 }, { 51, -25, 255 } },
    { "07005A98", { 51, -50, 256 }, { 51, -50, 255 } },
    { "07005A98", { 102, -76, 256 }, { 102, -76, 255 } },
    { "07005A98", { 102, -50, 256 }, { 102, -50, 255 } },
    { "07005A98", { 153, -101, 256 }, { 153, -101, 255 } },
    { "07005A98", { 153, -76, 256 }, { 153, -76, 255 } },
    { "07005B88", { 153, -101, 256 }, { 153, -101, 255 } },
    { "07005B88", { 153, -76, 256 }, { 153, -76, 255 } },
    { "07005B88", { 204, -127, -255 }, { 204, -128, -255 } },
    { "07005B88", { 204, -127, 256 }, { 204, -128, 255 } },
    { "07005B88", { 204, -101, 256 }, { 204, -101, 255 } },
    { "07005E60", { -256, 128, -255 }, { -257, 128, -255 } },
    { "07005E60", { -256, 128, 256 }, { -257, 128, 255 } },
    { "07005E60", { 255, -127, -255 }, { 255, -128, -255 } },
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

// Matching boundary edges in a single display list differ by one unit.
// Limit fixes to the original resource and position. Nearby vertices in
// other meshes can be deliberately separate, even a single unit apart.
constexpr VertexCorrection levelCorrections[] = {
    { "levels/bitdw/bitdw_seg7_vertex_070024F8", { 102, 717, -304 }, { 102, 717, -305 } },
    { "levels/bitdw/bitdw_seg7_vertex_070025D8", { 102, 819, -304 }, { 102, 819, -305 } },
    { "levels/bitdw/bitdw_seg7_vertex_07002D98", { 466, -1225, -303 }, { 466, -1225, -304 } },
    { "levels/bitdw/bitdw_seg7_vertex_07003D60", { -1074, 102, 52 }, { -1074, 102, 51 } },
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
