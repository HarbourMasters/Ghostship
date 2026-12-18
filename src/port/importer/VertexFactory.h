#pragma once

#include <fast/resource/factory/VertexFactory.h>

namespace SM64 {

class VertexFactoryV0 final : public Ship::ResourceFactoryBinary {
  public:
    std::shared_ptr<Ship::IResource> ReadResource(std::shared_ptr<Ship::File> file,
                                                  std::shared_ptr<Ship::ResourceInitData> initData) override;
};

} // namespace SM64
