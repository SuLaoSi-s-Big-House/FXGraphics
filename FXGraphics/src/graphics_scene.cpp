#include "graphics_scene.h"

#include <assert.h>
#include "glad.h"
#include "glm.hpp"
#include "basic_log.h"
#include "graphics_window.h"
#include "graphics_printer.h"
#include "graphics_camera.h"
#include "graphics_texture.h"
#include "graphics_font_manager.h"
#include "graphics_texture_manager.h"

namespace FX {

    namespace {

        struct NormalGlobalInfo {
            glm::mat4 vMatrix = glm::mat4(1.0f);
            glm::mat4 pMatrix = glm::mat4(1.0f);
            glm::mat4 vpMatrix = glm::mat4(1.0f);
            vec2i viewport = { 0, 0 };
            vec2i renderPass = { 0, 0 };
        };

        constexpr auto RENDER_PASS_OFFSET = offsetof(NormalGlobalInfo, renderPass);

    }  // namespace

    GraphicsScene::GraphicsScene()
    {
        if (m_pEntityManager == nullptr)
        {
            m_pEntityManager = new GraphicsEntityManager(this);
        }
        if (m_pBufferManager == nullptr)
        {
            m_pBufferManager = new GraphicsBufferManager(this);
        }
    }

    GraphicsScene::~GraphicsScene()
    {
        if (m_pEntityManager != nullptr)
        {
            delete m_pEntityManager;
        }
        if (m_pBufferManager != nullptr)
        {
            delete m_pBufferManager;
        }
        for (auto&& pair : m_printerManager)
        {
            if (pair.second != nullptr)
            {
                pair.second->eraseScene(this);
            }
        }
        if (m_pCamera != nullptr)
        {
            m_pCamera->eraseScene(this);
        }
    }

    bool GraphicsScene::addEntity(GraphicsEntity* pEntity)
    {
        if (pEntity == nullptr)
        {
            BasicLog::out(BasicLog::kWarn, "Trying to add a null pointer as an entity, discard.");
            return false;
        }

        return m_pEntityManager->addEntity(pEntity);
    }

    bool GraphicsScene::removeEntity(GraphicsEntity* pEntity)
    {
        if (pEntity == nullptr)
        {
            BasicLog::out(BasicLog::kWarn, "Trying to remove a null pointer from entities, discard.");
            return false;
        }

        return m_pEntityManager->removeEntity(pEntity);
    }

    bool GraphicsScene::dirtyEntity(GraphicsEntity* pEntity, DirtyType type)
    {
        if (pEntity == nullptr)
        {
            BasicLog::out(BasicLog::kWarn, "Trying to set a null pointer entity dirty, discard.");
            return false;
        }

        return m_pEntityManager->dirtyEntity(pEntity, type);
    }

    bool GraphicsScene::addPrinter(GraphicsPrinter* pPrinter, EntityType type)
    {
        if (pPrinter == nullptr)
        {
            BasicLog::out(BasicLog::kWarn, "Trying to add a null pointer as a printer, discard.");
            return false;
        }

        auto itr = m_printerManager.find(type);
        if (itr != m_printerManager.end())
        {
            if (itr->second == pPrinter)
            {
                return false;
            }

            itr->second->eraseScene(this);
            pPrinter->addScene(this);
            itr->second = pPrinter;
        }
        else
        {
            m_printerManager.insert({ type, pPrinter });
            pPrinter->addScene(this);
        }

        return true;
    }

    bool GraphicsScene::removePrinter(GraphicsPrinter* pPrinter, EntityType type)
    {
        if (pPrinter == nullptr)
        {
            BasicLog::out(BasicLog::kWarn, "Trying to remove a null pointer from printers, discard.");
            return false;
        }

        auto itr = m_printerManager.find(type);
        if (itr != m_printerManager.end() && itr->second == pPrinter)
        {
            pPrinter->eraseScene(this);
            m_printerManager.erase(itr);
            return true;
        }

        return false;
    }

    bool GraphicsScene::removePrinter(GraphicsPrinter* pPrinter)
    {
        if (pPrinter == nullptr)
        {
            BasicLog::out(BasicLog::kWarn, "Trying to remove a null pointer from printers, discard.");
            return false;
        }

        bool success = false;
        for (auto itr = m_printerManager.begin(); itr != m_printerManager.end();)
        {
            if (itr->second == pPrinter)
            {
                pPrinter->eraseScene(this);
                itr = m_printerManager.erase(itr);
                success = true;
            }
            else
            {
                itr++;
            }
        }

        return success;
    }

    void GraphicsScene::bindCamera(GraphicsCamera* pCamera)
    {
        if (pCamera == nullptr)
        {
            BasicLog::out(BasicLog::kWarn, "Trying to bind a null pointer as a camera, discard.");
            return;
        }

        if (m_pCamera != nullptr)
        {
            m_pCamera->eraseScene(this);
        }
        m_pCamera = pCamera;
        pCamera->addScene(this);
    }

    void GraphicsScene::unbindCamera()
    {
        if (m_pCamera != nullptr)
        {
            m_pCamera->eraseScene(this);
            m_pCamera = nullptr;
        }
    }

    void GraphicsScene::draw()
    {
        assert(m_pEntityManager != nullptr);
        assert(m_pBufferManager != nullptr);

        generate();

        auto pWindow = GraphicsWindow::currentWindow();
        if (pWindow == nullptr)
        {
            assert(0);
            BasicLog::out(BasicLog::kWarn, "No window is used, cannot get draw a scene.");
            return;
        }

        if (pWindow->size() == vec2us{0, 0})
        {
            return;
        }

        beforeDraw();

        auto& typeMap = GraphicsEntity::entityTypeMap();
        auto& vendor = pWindow->vendor();

        auto drawImpl = [&typeMap, &vendor, this](unsigned int pipe, unsigned int command) {

            auto pUbo = static_cast<UBOInfo*>(m_globalUbo.getOrCreate());
            assert(pUbo != nullptr);
            pUbo->bind();
            auto pass = static_cast<int>(pipe);
            pUbo->setSubData(RENDER_PASS_OFFSET, sizeof(int), &pass);
            pUbo->bind(0);

            for (auto& pair : m_pEntityManager->m_container)
            {
                auto type = pair.first;
                if (typeMap.count(type) == 0)
                {
                    BasicLog::out(BasicLog::kWarn, "You should register type [", type, "] first before drawing.");
                    continue;
                }
                auto mode = typeMap.find(type)->second;

                auto pPrinter = m_printerManager[type];
                if (pPrinter == nullptr || pPrinter->isReady() == false)
                {
                    BasicLog::out(BasicLog::kWarn, "Cannot draw entities of type [", type, "] because printer is not ready.");
                    continue;
                }
                pPrinter->setCompatible(vendor.find("Intel") != std::string::npos);
                pPrinter->use(pipe);

                for (int i = 0; i < pair.second.size(); i++)
                {
                    auto& list = pair.second[i];
                    if (list.entityList.empty())
                    {
                        continue;
                    }
                    assert(list.isDirty() == false);

                    if (isTextType(pair.first))
                    {
                        if (list.font.valid() == false)
                        {
                            continue;
                        }

                        auto fontInfo = GraphicsFontManager::instance().queryFont(list.font);

                        if (fontInfo.pTexture == nullptr)
                        {
                            continue;
                        }

                        auto pTexture = static_cast<TextureInfo*>(const_cast<GraphicsTexture*>(fontInfo.pTexture)->getOrCreate());
                        assert(pTexture != nullptr);
                        pTexture->bind(TextTextureUnit);
                    }
                    else if (isTextureType(pair.first))
                    {
                        auto& manager = GraphicsTextureManager::instance();

                        TextureBlock texBlock;
                        manager.query(list.texture[BaseColorTextureSlot], texBlock);

                        if (texBlock.pTexture != nullptr)
                        {
                            auto pTexture = static_cast<TextureInfo*>(const_cast<GraphicsTexture*>(texBlock.pTexture)->getOrCreate());
                            assert(pTexture != nullptr);
                            pTexture->bind(BaseColorTextureUnit);
                        }

                        texBlock = TextureBlock();
                        manager.query(list.texture[NormalTextureSlot], texBlock);

                        if (texBlock.pTexture != nullptr)
                        {
                            auto pTexture = static_cast<TextureInfo*>(const_cast<GraphicsTexture*>(texBlock.pTexture)->getOrCreate());
                            assert(pTexture != nullptr);
                            pTexture->bind(NormalTextureUnit);
                        }
                    }

                    auto& buffers = m_pBufferManager->generate(list, type, i);

                    assert(buffers.pDibos.size() == NormalCommandNum && buffers.pDibos[command] != nullptr);
                    auto pDibo = static_cast<DIBOInfo*>(buffers.pDibos[command]->getOrCreate());
                    assert(pDibo != nullptr);

                    if (pDibo->commandNum() == 0)
                    {
                        continue;
                    }

                    pDibo->bind();

                    auto pVao = static_cast<VAOInfo*>(buffers.pVao->getOrCreate());
                    assert(pVao != nullptr);
                    pVao->bind();
                    auto pEbo = static_cast<EBOInfo*>(buffers.pEbo->getOrCreate());
                    assert(pEbo != nullptr);
                    pEbo->bind();
                    auto pSsbo = static_cast<SSBOInfo*>(buffers.pSsbo->getOrCreate());
                    assert(pSsbo != nullptr);
                    pSsbo->bind(NormalProfileSlot);

                    pPrinter->draw(mode, pDibo->commandNum());
                }
            }
        };

        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);

        drawImpl(NormalOpaquePipeline, NormalOpaqueCommand);

        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        drawImpl(NormalTransPipeline, NormalTransCommand);

        afterDraw();
    }

    void GraphicsScene::generate()
    {
        assert(m_pEntityManager != nullptr);
        assert(m_pBufferManager != nullptr);

        for (auto& pair : m_pEntityManager->m_container)
        {
            auto type = pair.first;

            for (int i = 0; i < pair.second.size(); i++)
            {
                auto& list = pair.second[i];

                list.arrange();

                if (list.entityList.empty())
                {
                    continue;
                }

                if (list.isDirty())
                {
                    list.clean();
                    list.generate();

                    m_pBufferManager->accept(list, type, i);

                    list.setReady();
                }
            }
        }
    }

    void GraphicsScene::beforeDraw()
    {
        clear();
        bindGlobal();
    }

    void GraphicsScene::clear()
    {
        glDepthMask(GL_TRUE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClearDepth(1.0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void GraphicsScene::bindGlobal()
    {
        NormalGlobalInfo info;

        if (m_pCamera == nullptr)
        {
            info.vMatrix = info.pMatrix = info.vpMatrix = GraphicsCamera::defaultVPMatrix();
        }
        else
        {
            info.vMatrix = m_pCamera->vMatrix();
            info.pMatrix = m_pCamera->pMatrix();
            info.vpMatrix = m_pCamera->vPMatrix();
        }

        auto pWindow = GraphicsWindow::currentWindow();
        assert(pWindow != nullptr);
        auto size = pWindow->size();
        info.viewport = { size.x, size.y };

        auto pUbo = static_cast<UBOInfo*>(m_globalUbo.getOrCreate());
        assert(pUbo != nullptr);
        pUbo->bind();
        pUbo->setData(sizeof(info), &info);
        pUbo->bind(0);

        glViewport(0, 0, size.x, size.y);
    }

    void GraphicsScene::afterDraw()
    {
        unbind();

#if defined(_DEBUG) || defined(DEBUG)
        assert(glGetError() == 0);
#endif
    }

    void GraphicsScene::unbind()
    {
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, 0);
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);
        glBindBufferBase(GL_UNIFORM_BUFFER, 0, 0);
        glActiveTexture(GL_TEXTURE0 + BaseColorTextureUnit);
        glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
        glActiveTexture(GL_TEXTURE0 + NormalTextureUnit);
        glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
        glActiveTexture(GL_TEXTURE0 + TextTextureUnit);
        glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
        glActiveTexture(GL_TEXTURE0);
    }

} // namespace FX
