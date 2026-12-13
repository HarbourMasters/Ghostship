#include "VertexFactory.h"
#include <fast/resource/type/Vertex.h>
#include <libultraship/libultra/gbi.h>
#include <algorithm>
#include <array>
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
constexpr VertexCorrection corrections[] = {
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

    // The short staircase before the Piranha Plant is placed at
    // (2305, 2432, -255). Seat the bottom tread on y = 2304 and
    // extend the top riser to x = 2048, including its distant mesh.
    { "070056D8", { 255, -127, -255 }, { 255, -128, -255 } },
    { "070056D8", { 255, -127, 256 }, { 255, -128, 256 } },
    { "070056D8", { 204, -127, -255 }, { 204, -128, -255 } },
    { "070056D8", { 204, -127, 256 }, { 204, -128, 256 } },
    { "07005B88", { 204, -127, -255 }, { 204, -128, -255 } },
    { "07005B88", { 204, -127, 256 }, { 204, -128, 256 } },
    { "07005E60", { 255, -127, -255 }, { 255, -128, -255 } },
    { "07005E60", { 255, -127, 256 }, { 255, -128, 256 } },
    { "070056D8", { -256, 102, -255 }, { -257, 102, -255 } },
    { "070056D8", { -256, 102, 256 }, { -257, 102, 256 } },
    { "070056D8", { -256, 128, -255 }, { -257, 128, -255 } },
    { "070056D8", { -256, 128, 256 }, { -257, 128, 256 } },
    { "07005E60", { -256, 128, -255 }, { -257, 128, -255 } },
    { "07005E60", { -256, 128, 256 }, { -257, 128, 256 } },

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

} // namespace

std::shared_ptr<Ship::IResource> VertexFactoryV0::ReadResource(std::shared_ptr<Ship::File> file,
                                                               std::shared_ptr<Ship::ResourceInitData> initData) {
    Fast::ResourceFactoryBinaryVertexV0 factory;
    auto resource = factory.ReadResource(file, initData);
    constexpr std::string_view prefix = "levels/wf/wf_seg7_vertex_";
    const std::string_view path = initData->Path;
    if (!resource || initData->IsCustom || !path.starts_with(prefix)) {
        return resource;
    }

    const auto name = path.substr(prefix.size());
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
