#ifndef _GRAPHICS_TEXTURE_MANAGER_H_
#define _GRAPHICS_TEXTURE_MANAGER_H_

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

#include "basic_vector.h"
#include "graphics_material.h"
#include "graphics_texture.h"

namespace FX {

    struct ImageBlock {
        const BasicImage<>* pImage = nullptr;
        vec2f scale = { 1.0f, 1.0f };
        unsigned int slice = 0;
        TextureHandle textureHandle = InvalidHandle;
    };

    struct TextureBlock {
        const GraphicsTexture* pTexture = nullptr;
    };

    class GraphicsTextureManager {
    public:
        static GraphicsTextureManager& instance(void);

        ImageHandle registerImage(const BasicImage<>& image);
        ImageHandle registerImage(const std::string& path);
        std::vector<ImageHandle> registerImage(const std::vector<std::string>& paths);

        bool unregisterImage(ImageHandle handle);

        bool valid(ImageHandle handle) const;

        bool query(ImageHandle handle, ImageBlock& imgBlock) const;
        bool query(ImageHandle handle, TextureHandle& texHandle) const;
        bool query(TextureHandle handle, TextureBlock& texBlock) const;

    private:
        GraphicsTextureManager(void);
        ~GraphicsTextureManager(void) = default;

        void addDefaultImage(void);

        TextureHandle findBestTexture(unsigned char level, unsigned char channels);

    private:
        struct ImageData {
            std::unique_ptr<BasicImage<>> pImage;
            TextureHandle texture = InvalidHandle;
            unsigned int slice = 0;
            vec2f scale = { 1.0f, 1.0f };
        };

        std::vector<ImageData> m_imagePool;
        std::vector<unsigned int> m_freeList;

        struct TextureData {
            std::unique_ptr<GraphicsTexture> pTexture;
            std::vector<unsigned int> freeList;
        };

        std::vector<TextureData> m_texturePool;
        std::unordered_map<unsigned long long, std::vector<TextureHandle>> m_textureMap;
    };

} // namespace FX

#endif // _GRAPHICS_TEXTURE_MANAGER_H_
