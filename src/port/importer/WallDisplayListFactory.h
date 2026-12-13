#pragma once

#include <ship/resource/ResourceFactoryBinary.h>

namespace SM64 {
class WallDisplayListFactory final : public Ship::ResourceFactoryBinary {
    bool mStockWalls;

  public:
    explicit WallDisplayListFactory(bool stockWalls) : mStockWalls(stockWalls) {
    }
    std::shared_ptr<Ship::IResource> ReadResource(std::shared_ptr<Ship::File> file,
                                                  std::shared_ptr<Ship::ResourceInitData> initData) override;
};
} // namespace SM64
