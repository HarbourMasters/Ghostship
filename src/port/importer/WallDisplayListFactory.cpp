#include "WallDisplayListFactory.h"
#include <fast/resource/factory/DisplayListFactory.h>
#include <fast/resource/type/DisplayList.h>
#include <libultraship/libultra/gbi.h>

namespace SM64 {
namespace {
// Subdivide the inside face of each breakable wedge. A narrow band of the
// existing brick texture marks the diagonal without a hole or a depth decal.
// Move both endpoints 1/160 of the way toward the opposite corner,
// interpolating the UVs so the mortar lines run continuously through the band.
struct WallFace {
    Vtx vertices[5]{};

    WallFace(bool right) {
        const short u = right ? 990 : 1992;
        const short farU = right ? -1032 : 0;
        const unsigned char normal = right ? 129 : 127;
        vertices[0] = { { { 0, -384, 128 }, 0, { u, 3032 }, { normal, 0, 0, 255 } } };
        vertices[1] = { { { 0, 384, 128 }, 0, { u, 0 }, { normal, 0, 0, 255 } } };
        vertices[2] = { { { 0, 384, -379 }, 0, { farU, 0 }, { normal, 0, 0, 255 } } };
        vertices[3] = vertices[0];
        vertices[4] = vertices[2];
        vertices[0].v.ob[1] += 768.0f / 160;
        vertices[0].v.tc[1] -= 19;
        vertices[2].v.ob[2] += 507.0f / 160;
        vertices[2].v.tc[0] += right ? 13 : 12;
    }
};

// Both stock walls use the same light. Keep its direction and the face
// normals so the joint follows the brickwork as the camera turns. Use
// full Light storage for both slots because Fast3D reads a full light.
constexpr Light stockDiffuse = { { { 255, 255, 255 }, 0, { 255, 255, 255 }, 0, { 40, 40, 40 }, 0 } };
constexpr Light stockAmbient = { { { 102, 102, 102 }, 0, { 102, 102, 102 }, 0, {}, 0 } };
constexpr Light jointDiffuse = { { { 160, 160, 160 }, 0, { 160, 160, 160 }, 0, { 40, 40, 40 }, 0 } };
constexpr Light jointAmbient = { { { 84, 84, 84 }, 0, { 84, 84, 84 }, 0, {}, 0 } };
} // namespace

std::shared_ptr<Ship::IResource>
WallDisplayListFactory::ReadResource(std::shared_ptr<Ship::File> file,
                                     std::shared_ptr<Ship::ResourceInitData> initData) {
    Fast::ResourceFactoryBinaryDisplayListV0 factory;
    auto resource = factory.ReadResource(file, initData);
    if (!mStockWalls || !resource || initData->IsCustom) {
        return resource;
    }
    const bool right = initData->Path == "levels/wf/wf_seg7_dl_0700F170";
    if (!right && initData->Path != "levels/wf/wf_seg7_dl_0700F308") {
        return resource;
    }
    auto list = std::static_pointer_cast<Fast::DisplayList>(resource);
    auto& dl = list->Instructions;
    // Only replace the stock inner triangle. Preserve the other face and
    // texture setup and leave different layouts alone.
    if (list->UCode != ucode_f3d || dl.size() != 11 || dl[6].words.w0 != 0x3200600C || dl[6].words.w1 != 0 ||
        dl[7].words.w0 != (right ? 0x8C740747u : 0x77FC0F80u) ||
        dl[7].words.w1 != (right ? 0xD9707750u : 0xAB4DA6FFu) || dl[8].words.w0 != 0xBF000000 ||
        dl[8].words.w1 != 0x000A14 || dl[9].words.w0 != 0xBF000000 || dl[9].words.w1 != 0x1E2832 ||
        dl[10].words.w0 != 0xB8000000) {
        return resource;
    }
    static const WallFace faces[] = { WallFace(false), WallFace(true) };
    const auto* v = faces[right].vertices;
    const Gfx outer = dl[right ? 9 : 8];
    const Gfx end = dl.back();
    dl.resize(8);
    dl.push_back(outer);
    dl.push_back(gsSPVertex(v, 5, 0));
    // Opposite walls have opposite winding. Keep the inner and band
    // triangles facing the same way as the original brickwork.
    const auto triangle = [&](int a, int b, int c) { dl.push_back(gsSP1Triangle(a, right ? b : c, right ? c : b, 0)); };
    triangle(0, 1, 2);
    dl.push_back(gsSPLight(&jointDiffuse, 1));
    dl.push_back(gsSPLight(&jointAmbient, 2));
    triangle(3, 0, 2);
    triangle(3, 2, 4);
    dl.push_back(gsSPLight(&stockDiffuse, 1));
    dl.push_back(gsSPLight(&stockAmbient, 2));
    dl.push_back(end);
    return resource;
}
} // namespace SM64
