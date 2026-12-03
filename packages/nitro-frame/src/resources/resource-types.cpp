#include "nitro-frame/resources/resource-types.h"

namespace nitro::frame
{
    ResourceSize ResourceSize::bufferAbsolute(size_t bytes)
    {
        ResourceSize size;

        size.type = ResourceSize::Type::Absolute;
        size.bytesPerTile = bytes;

        return size;
    };
    Extent2D ResourceSize::calculateTextureExtent(Extent2D view) const
    {

        switch (type)
        {
        case Type::Absolute:
            return {width, height};
        case Type::ViewRelative:
            return viewRelativeExtent(view, scale);
        default:
            assert(false);
            return {1, 1};
        }
    };

    ResourceSize ResourceSize::bufferViewRelative(size_t bytesPerPixel, float scale)
    {
        ResourceSize size;

        size.type = ResourceSize::Type::ViewRelative;
        size.bytesPerTile = bytesPerPixel;
        size.scale = scale;

        return size;
    };
    ResourceSize ResourceSize::bufferTileRelative(uint32_t tileSize, size_t bytesPerTile)
    {
        ResourceSize size;

        size.type = ResourceSize::Type::TileRelative;
        size.bytesPerTile = bytesPerTile;
        size.tileSize = tileSize;

        return size;
    };

    ResourceSize ResourceSize::textureAbsolute(uint32_t w, uint32_t h)
    {
        ResourceSize size;

        size.type = ResourceSize::Type::Absolute;
        size.width = std::max(w, 1u);
        size.height = std::max(h, 1u);

        return size;
    };
    ResourceSize ResourceSize::textureViewRelative(float scale)
    {
        ResourceSize size;

        size.type = ResourceSize::Type::ViewRelative;
        size.scale = scale;

        return size;
    };

    size_t ResourceSize::calculateBufferSize(Extent2D view) const
    {
        switch (type)
        {
        case Type::ViewRelative:
        {
            auto resolvedExtent = viewRelativeExtent(view, scale);
            return std::max(size_t(1), size_t(resolvedExtent.width) * resolvedExtent.height * bytesPerTile);
        }
        case Type::TileRelative:
        {

            uint32_t tilesX = (view.width + tileSize - 1) / tileSize;
            uint32_t tilesY = (view.height + tileSize - 1) / tileSize;
            return std::max(size_t(1), size_t(tilesX) * tilesY * bytesPerTile);
        }

        default:

            return std::max(bytesPerTile, size_t(1));
        }
    }
} // namespace nitro::frame
