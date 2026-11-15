#include <random>
#include <glm.hpp>
#include "graphics_window.h"
#include "graphics_entity.h"
#include "graphics_scene.h"
#include "graphics_printer.h"
#include "graphics_camera.h"
#include "graphics_font_manager.h"
#include "graphics_texture_manager.h"
#include "surf_text_item.h"
#include "logic_camera.h"
#include "basic_vector.h"

class Box : public FX::GraphicsEntity {
public:
    Box(void) : GraphicsEntity(FX::NormalTextureFaceID_CN), m_position({ 0.0f, 0.0f, 0.0f, 1.0f }) {}
    explicit Box(float x, float y, float z, float radius) : GraphicsEntity(FX::NormalTextureFaceID_CN),
        m_position({ x, y, z, radius }) {}

    ~Box(void) = default;

    void generate(void) override
    {
        m_vertex = {
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
        };
        m_normal = {
            1, 0, 0,  1, 0, 0,  1, 0, 0,  1, 0, 0,
            -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0,
            0, 1, 0,  0, 1, 0,  0, 1, 0,  0, 1, 0,
            0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0,
            0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 1,
            0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1,
        };
        m_uv = {
            0, 1, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0,
            0, 1, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0,
            0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0,
            0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0,
            0, 1, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0,
            0, 1, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0,
        };
        m_index = {
            0, 1, 2, 1, 3, 2,
            4, 5, 6, 5, 7, 6,
            8, 9, 10, 9, 11, 10,
            12, 13, 14, 13, 15, 14,
            16, 17, 18, 17, 19, 18,
            20, 21, 22, 21, 23, 22,
        };
    }

private:
    FX::vec4f m_position;
};

class Cube : public FX::GraphicsEntity {
public:
    Cube(void) : GraphicsEntity(FX::NormalTextureFaceID_C), m_position({ 0.0f, 0.0f, 0.0f, 1.0f }) {}
    explicit Cube(float x, float y, float z, float radius) : GraphicsEntity(FX::NormalTextureFaceID_C),
        m_position({ x, y, z, radius }) {
    }

    ~Cube(void) = default;

    void generate(void) override
    {
        m_vertex = {
            m_position.x, m_position.y + m_position.w, m_position.z,
            m_position.x, m_position.y + m_position.w, m_position.z,
            m_position.x, m_position.y + m_position.w, m_position.z,
            m_position.x, m_position.y + m_position.w, m_position.z,
            m_position.x, m_position.y - m_position.w, m_position.z,
            m_position.x, m_position.y - m_position.w, m_position.z,
            m_position.x, m_position.y - m_position.w, m_position.z,
            m_position.x, m_position.y - m_position.w, m_position.z,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z - m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z - m_position.w,
            m_position.x + m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x - m_position.w, m_position.y + m_position.w, m_position.z + m_position.w,
            m_position.x + m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
            m_position.x - m_position.w, m_position.y - m_position.w, m_position.z + m_position.w,
        };
        m_normal = {
            0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0,
            0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0,
            0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0,
            0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0,
            1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0,
            0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1,
            -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0,
            0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1,
        };
        m_uv = {
            0.125f, 0, 0, 0.375f, 0, 0, 0.625f, 0, 0, 0.875f, 0, 0,
            0.125f, 1, 0, 0.375f, 1, 0, 0.625f, 1, 0, 0.875f, 1, 0,
            0, 0.25f, 0, 0.25f, 0.25f, 0, 0.5f, 0.25f, 0, 0.75f, 0.25f, 0, 1, 0.25f, 0,
            0, 0.75f, 0, 0.25f, 0.75f, 0, 0.5f, 0.75f, 0, 0.75f, 0.75f, 0, 1, 0.75f, 0,
            0, 0.25f, 0, 0.25f, 0.25f, 0, 0, 0.75f, 0, 0.25f, 0.75f, 0,
            0.25f, 0.25f, 0, 0.5f, 0.25f, 0, 0.25f, 0.75f, 0, 0.5f, 0.75f, 0,
            0.5f, 0.25f, 0, 0.75f, 0.25f, 0, 0.5f, 0.75f, 0, 0.75f, 0.75f, 0,
            0.75f, 0.25f, 0, 1, 0.25f, 0, 0.75f, 0.75f, 0, 1, 0.75f, 0,
        };
        m_index = {
            0, 8, 9, 1, 9, 10, 2, 10, 11, 3, 11, 12,
            4, 14, 13, 5, 15, 14, 6, 16, 15, 7, 17, 16,
            18, 20, 21, 18, 21, 19,
            22, 24, 25, 22, 25, 23,
            26, 28, 29, 26, 29, 27,
            30, 32, 33, 30, 33, 31,
        };
    }

private:
    FX::vec4f m_position;
};

class AxisLine : public FX::GraphicsEntity {
public:
    explicit AxisLine(const FX::vec3f& dir) : GraphicsEntity(FX::NormalLineID), m_direction(dir) {}

    void generate(void) override
    {
        m_vertex = { 0, 0, 0, m_direction.x * 5.0f * m_scale, m_direction.y * 5.0f * m_scale, m_direction.z * 5.0f * m_scale };
        m_normal = m_vertex;
        m_uv = m_vertex;
        m_index = { 0, 1 };
    }

    void setScale(float scale)
    {
        if (!FX::Math::isEqual(m_scale, scale))
        {
            m_scale = scale;
            m_profile.matrix = glm::scale(glm::mat4(1.0f), glm::vec3(scale));
            setDirty(FX::MatrixDirty);
        }
    }

private:
    FX::vec3f m_direction;
    float m_scale = 1.0f;
};

class AxisCone : public FX::GraphicsEntity {
public:
    explicit AxisCone(const FX::vec3f& dir) : GraphicsEntity(FX::NormalFaceID), m_direction(dir) {}

    void generate(void) override
    {
        const float height = 1.0f;
        const float radius = 0.3f;
        const int   segments = 16;

        float h = height * m_scale;
        float r = radius * m_scale;

        glm::vec3 d = glm::normalize(glm::vec3(m_direction.x, m_direction.y, m_direction.z));
        glm::vec3 tip = d * 5.0f * m_scale;
        glm::vec3 base_center = tip - d * h;

        glm::vec3 u;
        if (std::abs(d.x) < 0.9f)
            u = glm::normalize(glm::cross(d, glm::vec3(1.0f, 0.0f, 0.0f)));
        else
            u = glm::normalize(glm::cross(d, glm::vec3(0.0f, 1.0f, 0.0f)));
        glm::vec3 v = glm::normalize(glm::cross(d, u));

        std::vector<glm::vec3> base_pts(segments);
        std::vector<glm::vec3> side_normals(segments);
        for (int i = 0; i < segments; ++i) {
            float angle = 2.0f * glm::pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
            base_pts[i] = base_center + r * (std::cos(angle) * u + std::sin(angle) * v);
            glm::vec3 edge_dir = glm::normalize(base_pts[i] - tip);
            glm::vec3 tangent  = glm::cross(d, glm::normalize(base_pts[i] - base_center));
            side_normals[i] = glm::normalize(glm::cross(edge_dir, tangent));
        }

        m_vertex.clear();
        m_normal.clear();
        m_uv.clear();
        m_index.clear();

        unsigned int idx = 0;

        for (int i = 0; i < segments; ++i) {
            int j = (i + 1) % segments;
            glm::vec3 tip_n = glm::normalize(side_normals[i] + side_normals[j]);

            m_vertex.insert(m_vertex.end(), {tip.x, tip.y, tip.z});
            m_normal.insert(m_normal.end(), {tip_n.x, tip_n.y, tip_n.z});

            m_vertex.insert(m_vertex.end(), {base_pts[i].x, base_pts[i].y, base_pts[i].z});
            m_normal.insert(m_normal.end(), {side_normals[i].x, side_normals[i].y, side_normals[i].z});

            m_vertex.insert(m_vertex.end(), {base_pts[j].x, base_pts[j].y, base_pts[j].z});
            m_normal.insert(m_normal.end(), {side_normals[j].x, side_normals[j].y, side_normals[j].z});

            m_index.insert(m_index.end(), {idx, idx + 1, idx + 2});
            idx += 3;
        }

        glm::vec3 base_normal = -d;
        for (int i = 0; i < segments; ++i) {
            int j = (i + 1) % segments;

            m_vertex.insert(m_vertex.end(), {base_center.x, base_center.y, base_center.z});
            m_normal.insert(m_normal.end(), {base_normal.x, base_normal.y, base_normal.z});

            m_vertex.insert(m_vertex.end(), {base_pts[j].x, base_pts[j].y, base_pts[j].z});
            m_normal.insert(m_normal.end(), {base_normal.x, base_normal.y, base_normal.z});

            m_vertex.insert(m_vertex.end(), {base_pts[i].x, base_pts[i].y, base_pts[i].z});
            m_normal.insert(m_normal.end(), {base_normal.x, base_normal.y, base_normal.z});

            m_index.insert(m_index.end(), {idx, idx + 1, idx + 2});
            idx += 3;
        }

        m_uv = m_vertex;
    }

    void setScale(float scale)
    {
        if (!FX::Math::isEqual(m_scale, scale))
        {
            m_scale = scale;
            m_profile.matrix = glm::scale(glm::mat4(1.0f), glm::vec3(scale));
            setDirty(FX::MatrixDirty);
        }
    }

private:
    FX::vec3f m_direction;
    float m_scale = 1.0f;
};

std::random_device rDevice;
std::mt19937 rEngine(rDevice());
std::uniform_int_distribution<> range(0, 7);

int main(void)
{
    auto name1 = FX::GraphicsFontManager::instance().loadFontFile("./font/HarmonyOS_Sans_SC_Regular.ttf");
    auto name2 = FX::GraphicsFontManager::instance().loadFontFile("./font/AlibabaPuHuiTi-3-55-Regular.ttf");

    std::vector<std::string> images = {
        "./image/brick.jpg",
        "./image/brick_normal.jpg",
    };

    auto handles = FX::GraphicsTextureManager::instance().registerImage(images);

    FX::GraphicsWindow window1(800, 600);
    window1.use();
    window1.frame();

    FX::GraphicsWindow window2(800, 600);
    window2.use();
    window2.frame();

    Box* boxs[8] = {};
    for (int i = 0; i < 8; i++)
    {
        boxs[i] = new Box(5 * std::sin(2 * 3.1415926f * i / 8), 5 * std::cos(2 * 3.1415926f * i / 8), 0.0f, 1.0f);

        auto profile = boxs[i]->profile();
        profile.texture.setImage(FX::BaseColorTextureSlot, handles[0]);
        profile.texture.setImage(FX::NormalTextureSlot, handles[1]);
        boxs[i]->setProfile(profile);
    }

    FX::GraphicsNormalPrinter printer1;
    std::ifstream ifs;
    ifs.open("./shader/normal_world.vert");
    printer1.addShader(FX::GPUItemType::kVtxShader, ifs);
    ifs.close();
    ifs.open("./shader/normal_world.frag");
    printer1.addShader(FX::GPUItemType::kFrgShader, ifs);
    ifs.close();

    FX::GraphicsNormalPrinter printer2;
    ifs.open("./shader/normal_world.vert");
    printer2.addShader(FX::GPUItemType::kVtxShader, ifs);
    ifs.close();
    ifs.open("./shader/normal_world_phong.frag");
    printer2.addShader(FX::GPUItemType::kFrgShader, ifs);
    ifs.close();

    FX::GraphicsNormalPrinter printer3;
    ifs.open("./shader/normal_screen_text.vert");
    printer3.addShader(FX::GPUItemType::kVtxShader, ifs);
    ifs.close();
    ifs.open("./shader/normal_screen_text.frag");
    printer3.addShader(FX::GPUItemType::kFrgShader, ifs);
    ifs.close();

    FX::GraphicsNormalPrinter printer4;
    ifs.open("./shader/normal_world_texture_c_phong.vert");
    printer4.addShader(FX::GPUItemType::kVtxShader, ifs);
    ifs.close();
    ifs.open("./shader/normal_world_texture_c_phong.frag");
    printer4.addShader(FX::GPUItemType::kFrgShader, ifs);
    ifs.close();

    FX::GraphicsNormalPrinter printer5;
    ifs.open("./shader/normal_world_texture_cn_phong.vert");
    printer5.addShader(FX::GPUItemType::kVtxShader, ifs);
    ifs.close();
    ifs.open("./shader/normal_world_texture_cn_phong.frag");
    printer5.addShader(FX::GPUItemType::kFrgShader, ifs);
    ifs.close();

    FX::GraphicsScene scene;
    scene.addPrinter(&printer2, FX::NormalFaceStripID);
    scene.addPrinter(&printer1, FX::NormalFaceID);
    scene.addPrinter(&printer1, FX::NormalLineID);
    scene.addPrinter(&printer3, FX::ScreenTextID);
    scene.addPrinter(&printer4, FX::NormalTextureFaceID_C);
    scene.addPrinter(&printer5, FX::NormalTextureFaceID_CN);
    for (int i = 0; i < 8; i++)
    {
        scene.addEntity(boxs[i]);
    }

    AxisLine axisX({ 1, 0, 0 });
    AxisCone coneX({ 1, 0, 0 });
    AxisLine axisY({ 0, 1, 0 });
    AxisCone coneY({ 0, 1, 0 });
    AxisLine axisZ({ 0, 0, 1 });
    AxisCone coneZ({ 0, 0, 1 });

    scene.addEntity(&axisX);
    scene.addEntity(&coneX);
    scene.addEntity(&axisY);
    scene.addEntity(&coneY);
    scene.addEntity(&axisZ);
    scene.addEntity(&coneZ);

    FX::LogicObserveCamera camera(&window1);
    scene.bindCamera(&camera.get());

    FX::BasicBounding<> box;
    box.expand(FX::vec3f{ 6, 6, 6 });
    box.expand(FX::vec3f{ -6, -6, -6 });
    camera.observe(box);

    FX::SurfTextEntity text1;
    {
        auto profile = text1.profile();
        profile.font = { name1, 16 };
        profile.baseColor = { 0, 200, 255, 255 };
        text1.setProfile(profile);
        scene.addEntity(&text1);
        text1.setPosition({ 5, 5 });
    }

    FX::SurfTextEntity text2;
    {
        auto profile = text2.profile();
        profile.font = { name1, 12 };
        profile.baseColor = { 200, 200, 200, 255 };
        text2.setProfile(profile);
        scene.addEntity(&text2);
        text2.setPosition({ 5, 545 });
    }

    int i = 0;
    int n = 0;
    long long sumT = 0;
    int frames = 0;
    int fps = 0;
    auto last = std::chrono::high_resolution_clock::now();
    while (!window1.shouldClose() && !window2.shouldClose())
    {
        auto now = std::chrono::high_resolution_clock::now();
        auto dur = std::chrono::duration_cast<std::chrono::microseconds>(now - last).count();
        last = now;
        sumT += dur;

        auto& interactor = window1.interactor();
        auto flag = interactor.enventFlag();

        {
            if (sumT >= 5e5)
            {
                fps = static_cast<int>(1e6f * frames / sumT + 0.5f);
            }

            std::string str = "FPS: " + std::to_string(fps) + "\n";

            auto size = window1.size();
            str += "窗口大小: [" + std::to_string(size.x) + ", " + std::to_string(size.y) + "]\n";

            if (interactor.isCursorIn())
            {
                auto pos = interactor.cursorPos();
                str += "鼠标位置: (" + std::to_string(pos.x) + ", " + std::to_string(pos.y) + ")\n";
            }
            else
            {
                str += "\n";
            }

            if (flag & FX::MouseDragFlag)
            {
                str += "正在拖拽\n";
            }

            text1.setText(str);
        }

        camera.process();
        axisX.setScale(camera.scale());
        coneX.setScale(camera.scale());
        axisY.setScale(camera.scale());
        coneY.setScale(camera.scale());
        axisZ.setScale(camera.scale());
        coneZ.setScale(camera.scale());

        {
            auto& cam = camera.get();
            auto& position = cam.position();
            auto& lookAt = cam.lookAt();
            glm::vec3 dir = glm::vec3(position.x - lookAt.x, position.y - lookAt.y, position.z - lookAt.z);
            auto dis = glm::length(dir);
            dir = glm::normalize(dir);

            std::string str = "观察中心: (" + std::to_string(lookAt.x) + ", " + std::to_string(lookAt.y) + ", " + std::to_string(lookAt.z) + ")\n";
            str += "相机方向: (" + std::to_string(dir.x) + ", " + std::to_string(dir.y) + ", " + std::to_string(dir.z) + ")\n";
            str += "相机距离: " + std::to_string(dis) + "\n";
            str += "缩放比例: " + std::to_string(camera.scale());

            text2.setText(str);

            if (flag & FX::WindowResizeFlag)
            {
                auto size = window1.size();
                text2.setPosition({ 5, size.y - 55 });
            }
        }

        if (n % 10 == 0)
        {
            FX::EntityProfile profile = boxs[i]->profile();
            profile.visible = true;
            boxs[i]->setProfile(profile);
            i = range(rEngine);
            profile = boxs[i]->profile();
            profile.visible = false;
            boxs[i]->setProfile(profile);
        }

        window1.use();
        scene.draw();
        window1.frame();

        if (n % 60 == 0)
        {
            window2.use();
            scene.draw();
            window2.frame();
        }

        if (sumT >= 5e5)
        {
            sumT = frames = 0;
        }

        n++;
        frames++;
    }

    for (int i = 0; i < 8; i++)
    {
        delete boxs[i];
    }
}
