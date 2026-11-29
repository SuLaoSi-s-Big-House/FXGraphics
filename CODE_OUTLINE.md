# FXGraphics 代码大纲（Code Outline）

> 定位：这是"代码地图"，只记录模块边界、关键类型、关键实现位置与设计约定，**不复制实现**。
> 用法：后续会话先读本文件，再按第 14 节索引跳读源码；改动结构/新增模块时同步更新本文件。
> 基准：分支 `add_texture3`，HEAD `a9ee77b add texture pipeline`，工作区干净。
> 代码风格提醒：全仓库大量 `friend class` 做访问控制（README 自己也说"不要学"），阅读时可直接顺着 friend 声明找反向依赖。

---

## 0. 30 秒速览

- 轻量 OpenGL 4.3 绘制框架，C++14，CMake 3.12+，仅适配 Windows（MSVC / MinGW）。
- 5 个库 + 1 个 demo：`FXMath`(纯头文件) → `FXBasic` → `FXGraphics` → `FXLogic` / `FXSurface` → `FXMain`(exe)。
- 渲染模型：`GraphicsEntity`(CPU 顶点) → `EntityList`(按 类型 / 纹理 / 字体 分批) → `BufferSet`(VAO+VBO+EBO+SSBO+DIBO) → `GraphicsPrinter`(program+shader) → 屏幕。
- 多窗口：`GraphicsGPUItem` 按窗口持有 GL 对象（`ItemInfo`），框架内只有"当前窗口"一个概念。
- 资源生命周期：**惰性创建**（首次 `getOrCreate`）+ **延迟销毁**（非当前窗口时排队到该窗口 `use()`）。
- 两趟绘制：不透明 pass(0) → 半透明 pass(1)，用 `GL_BLEND` / `glDepthMask` 与 shader 内 `discard` 共同区分。
- 目录产物：`bin/<Config>/{*.dll, FXMain.exe, shader/, font/}`；`bin/`、`build/` 均被 `.gitignore` 忽略。

---

## 1. 目录与产物

| 路径 | 内容 | 产物 |
|---|---|---|
| `FXMath/include/math_common.h` | `Math::PI`、`Math::isZero/isEqual` | `FXMath`（仅头文件；CMake 目标无实际产物） |
| `FXBasic/` | `vec2/3/4` 模板、`BasicImage`、`BasicBounding`、`BasicLog`、宏、平台宏 | `FXBasic.dll` |
| `FXGraphics/` | 核心：窗口、GPU 资源、场景、实体、缓冲、打印器、纹理/字体管理、相机、交互 | `FXGraphics.dll` |
| `FXApplication/logic/` | `LogicCamera` / `LogicObserveCamera`（鼠标交互相机） | `FXLogic.dll` |
| `FXApplication/surface/` | `Item`/`SurfItem`(占位)、`EntityBase`/`SurfEntity`/`SurfTextEntity`（屏幕空间实体） | `FXSurface.dll` |
| `FXMain/src/main.cpp` | 唯一可执行 demo：2 窗口 + 5 打印器 + 1 场景 + 文本/纹理/坐标轴 | `FXMain.exe` |
| `resources/` | shader 源、字体 ttf、MinGW 运行时 dll、`DEPLOY` 部署命令 | 拷到 `bin/<Config>/` |
| `thirdparty/` | glad / glfw / glm / stb（全部以子目录源码形式内置） | `glad`、`glfw`、`glm`、`stb` |
| `bin/`、`build/` | 构建输出，已被 gitignore；`bin/<Config>/image/` 是手工放的图片资源 | — |

---

## 2. 构建系统

### 2.1 顶层 `CmakeLists.txt`

- `3-16`：工程名 `FXG`、`BUILD_SHARED_LIBS=TRUE`、输出统一到 `${FXG_ROOT_DIR}/bin`、C++14、`USE_FOLDERS`、全局 `-DFXG_ROOT_DIR="..."`。
- `24-42`：平台适配。Windows 下 `CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS=TRUE`（无 dllexport 宏）；MSVC 加 `/utf-8` 且把 4100/4101/4189 升为错误；MinGW 加 `-O2`、`-mwindows`（无控制台）、去掉 dll 前缀；`VS_STARTUP_PROJECT=FXMain`。
- `44-50`：子目录顺序 `thirdparty → resources → FXMath → FXBasic → FXGraphics → FXApplication → FXMain`。
- `cmake.sh`：`mkdir build && cd build && cmake ..`（无生成器参数，默认 VS）。

### 2.2 目标依赖（CMake 级引用关系）

| 目标 | 源文件 | 链接 | 额外 include |
|---|---|---|---|
| `FXMath` | 仅 `math_common.h` | — | — （只通过 include 路径使用，不产生 dll） |
| `FXBasic` | `basic_log.cpp` | 无 | `FXMath/include` |
| `FXGraphics` | 16 个 cpp（`FXGraphics/CmakeLists.txt:38-55`） | `glad`、`glfw`、`FXBasic` | `glad/glfw/glm/stb`、`FXMath`、`FXBasic` |
| `FXLogic` | `logic_camera.cpp` | `FXBasic`、`FXGraphics` | 同上 + `FXGraphics` |
| `FXSurface` | `surf_item.cpp`、`surf_text_item.cpp` | `FXBasic`、`FXGraphics` | 同上 + `FXGraphics` |
| `FXMain` | `main.cpp` | `glad`、`glfw`、`FXBasic`、`FXGraphics`、`FXLogic`、`FXSurface` | 全模块；VS 调试工作目录设为 `bin/$<CONFIG>`（`FXMain/CmakeLists.txt:66-67`） |

依赖方向（单向，无环）：

```text
FXMath (header-only)
   └─→ FXBasic ──→ FXGraphics ──→ FXLogic / FXSurface ──→ FXMain
                      ↑
        glad / glfw / glm / stb（第三方，仅被 FXGraphics、FXMain 显式链接）
```

约定：`FXGraphics` **不依赖** `FXApplication`；上层功能只能向 Application 层加，不要反向 include。第三方库的显式链接只出现在 `FXGraphics` 与 `FXMain`（其余模块经 `FXGraphics` 传递获得）。

### 2.3 C++ 头文件引用关系（阅读时的真实依赖）

| 头文件 | 直接 include |
|---|---|
| `graphics_window.h` | `basic_vector`、`basic_macro`、`graphics_interactor` |
| `graphics_window_impl.h` | `glad.h`、`glfw3.h`、`basic_*`、`graphics_interactor` |
| `graphics_gpu_item.h` | `basic_macro` |
| `graphics_shader_program.h` | `graphics_gpu_item` |
| `graphics_printer.h` | `graphics_shader_program` |
| `graphics_material.h` | `glm.hpp`、`basic_vector`、`basic_image` |
| `graphics_entity.h` | `basic_vector`、`basic_macro`、`graphics_material` |
| `graphics_buffer.h` | `graphics_gpu_item` |
| `graphics_buffer_generator.h` | `glm.hpp`、`graphics_entity`、`graphics_texture_manager` |
| `graphics_buffer_manager.h` | `graphics_buffer` |
| `graphics_entity_manager.h` | `graphics_entity` |
| `graphics_scene.h` | `graphics_buffer`、`graphics_entity_manager`、`graphics_buffer_manager` |
| `graphics_texture.h` | `basic_image`、`graphics_gpu_item` |
| `graphics_texture_manager.h` | `graphics_material`、`graphics_texture` |
| `graphics_font_manager.h` | 仅标准库 + 前向声明（pImpl） |
| `graphics_camera.h` | `glm.hpp`、`gtc/matrix_transform.hpp`、`math_common`、`basic_vector` |
| `surf_item.h` → `graphics_entity`；`surf_text_item.h` → `surf_item`；`logic_camera.h` → `basic_bounding`、`graphics_camera` |

注意：`graphics_texture_manager.cpp` 定义 `STB_IMAGE_IMPLEMENTATION`，`graphics_font_manager.cpp` 定义 `STB_TRUETYPE_IMPLEMENTATION` —— **stb 实现只允许在这两个 TU 里出现**，新增文件再 define 会重复符号。

### 2.4 `resources/` 与 `DEPLOY`

| 子目录 | 行为 | 位置 |
|---|---|---|
| `shader/` | glob `*.h/*.vert/*.frag/*.geom` → 拷到 `bin/$<CONFIG>/shader` → 在目标目录执行 `expandw.exe` 把 `#include "xxx.h"` **原地展开**（`resources/shader/expandw.cpp`，入口 `340`，行替换 `204`）→ 删除 `*.exe`、`*.h` | `resources/shader/CmakeLists.txt:10-28` |
| `font/` | glob `*.ttf` → 拷到 `bin/$<CONFIG>/font` | `resources/font/CmakeLists.txt:10-20` |
| `runtime/` | 仅 MinGW：拷 `libgcc_s_seh-1.dll`、`libstdc++-6.dll`、`libwinpthread-1.dll` | `resources/runtime/CmakeLists.txt:14-29` |
| `DEPLOY/` | 自定义目标：先建 `shader/`、`font/` 目录，再依次 build `shader`、`font`、`runtime` 三个目标 | `resources/DEPLOY/CmakeLists.txt:10-18` |

**关键事实**：

1. `DEPLOY` 是 `ADD_CUSTOM_TARGET`（未加 `ALL`），**不在 `ALL_BUILD` 依赖里**（已核对 `build/ALL_BUILD.vcxproj`）。只编 `FXMain` 不会部署资源；必须显式构建 `DEPLOY`，例如 `cmake --build build --target DEPLOY --config Debug`。
2. 展开后的 shader 是**自包含**的：源码里保留 `#include` 片段，`bin` 里只剩展开结果。改 shader 片段后需重新构建 `shader`/`DEPLOY`，否则 `bin` 里是旧内容。
3. `del *.exe` 依赖 cmd 内建命令：VS 生成器的自定义步骤由 cmd 执行，可用；Ninja 等直接 CreateProcess 的生成器则可能报"找不到命令"。
4. `image/` **没有任何部署命令**，`bin/<Config>/image/*.jpg` 是手工放置的（`bin` 被 gitignore）。

### 2.5 构建/运行速查

```text
./cmake.sh                                   # 或 cmake -S . -B build
cmake --build build --config Debug           # 编库与 exe（不部署）
cmake --build build --target DEPLOY --config Debug   # 部署 shader/font/runtime
# 运行 FXMain 时工作目录必须是 bin/Debug（代码里用 ./shader ./font ./image 相对路径）
```

---

## 3. C++ 基础层（FXMath / FXBasic）

| 文件 | 关键类型/函数 | 要点 |
|---|---|---|
| `FXMath/include/math_common.h` | `Math::PI`、`Math::TOLERANCE(1e-6)`、`isZero`、`isEqual` | 全仓库浮点比较统一用这两个函数 |
| `FXBasic/include/basic_vector.h` | `vec2/3/4<T>` + 别名 `vec2f/d/i/us/uc`、`vec3f`、`vec4f/uc` | 带 `x/r/s` 等 union 别名；`operator==` 用 `Math::isEqual` |
| `FXBasic/include/basic_image.h` | `BasicImage<T>`、`AlphaType{kAllOpaque,kPartial,kAllTrans}`、`reference` 语义 | 构造即拷贝或引用外部内存；`alpha` 在构造时按像素统计；用于纹理/字形上传 |
| `FXBasic/include/basic_bounding.h` | `BasicBounding<T>`（`m_min/m_max`、`expand`、`center`、`contains`） | 相机 `observe/fit` 的输入 |
| `FXBasic/include/basic_log.h` | `BasicLog::out(LogType, ...)` 变参模板 | 直接 `std::cout`；`EnableLog`、`PrintTime` 为编译期开关 |
| `FXBasic/include/basic_macro.h` | `DELETE_COPY_CONSTRUCT`、`DELETE_MOVE_CONSTRUCT`、`DELETE_COPY_AND_MOVE_CONSTRUCT` | 几乎所有句柄类都不可拷贝 |
| `FXBasic/include/basic_platform.h` | `FX_WINDOWS` / `FX_APPLE`（后者 `#error`） | Windows 专用工程 |

---

## 4. FXGraphics 分层与主流程

```
GraphicsWindow（对外 API，pImpl）
   └─ GraphicsWindowImpl（GLFW 窗口/上下文、current-window、per-window ItemInfo 集合、Interactor）
        └─ GraphicsGPUItem ──(1..n)── ItemInfo        // 一个包装类，多窗口各一份 GL 句柄
             ├─ GraphicsShader / GraphicsProgram        (graphics_shader_program.*)
             ├─ GraphicsTextureBase / GraphicsTexture   (graphics_texture.*)
             └─ GraphicsBuffer 派生：VBO/EBO/SSBO/DIBO/UBO、GraphicsVAO

GraphicsScene ──> GraphicsEntityManager ──> EntityList ──> GraphicsEntity
     │            (type → vector<EntityList>)   (一批可合并的实体)
     ├──────────> GraphicsBufferManager ──> BufferSet(VAO,VBO×4,EBO,SSBO,DIBO×2)
     ├──────────> PrinterManager: map<EntityType, GraphicsPrinter*>
     ├──────────> GraphicsCamera（0 或 1）
     └──────────> GraphicsUBO m_globalUbo（全局 uniform 块）

单例管理器：GraphicsTextureManager、GraphicsFontManager
辅助：GraphicsInteractor（每窗口一个）、GraphicsCamera
```

### 4.1 一帧的完整顺序（`FXMain/src/main.cpp:417-515` 是标准范式）

1. `window.use()`：切换/确认 OpenGL 上下文，顺带 flush 该窗口的"待删除 GPU 对象"（`graphics_window_impl.cpp:164`）。
2. 业务侧更新：改 entity profile、`setDirty`、改文本、相机 `process()`。
3. `scene.draw()`（`graphics_scene.cpp:197`）：
   - `generate()`：整理/压缩 EntityList，重建脏实体顶点，向 BufferManager 报脏（`344`）。
   - `beforeDraw()`：`clear()`（清屏）+ `bindGlobal()`（相机矩阵 + viewport 写入 UBO，`392`）。
   - 两趟 `drawImpl(pipe, command)`：`(0,0)` 不透明、`(1,1)` 半透明；每趟遍历 `type → list`，绑纹理→取 `BufferSet`→绑 DIBO/VAO/EBO/SSBO→`printer.draw(mode, commandNum)`。
   - `afterDraw()`：解绑所有 GL 目标，Debug 下断言 `glGetError()==0`。
4. `window.frame()`：`glfwSwapBuffers` → `interactor.reset()` → `glfwPollEvents()`（`graphics_window_impl.cpp:180`）。

> 注意 `generate()` 和纹理/程序创建都是"用到才做"；换到第二个窗口时，同一场景的所有 GPU 资源会在该窗口首次绘制时**整套重新创建**。

---

## 5. GraphicsWindow 与 GraphicsGPUItem：多窗口 + GPU 生命周期

### 5.1 关键类型

| 类型 | 位置 | 作用 |
|---|---|---|
| `GraphicsWindow` | `graphics_window.h:14-38` | 对外 API：`use/frame/size/shouldClose/vendor/interactor/currentWindow`，仅持 `GraphicsWindowImpl*` |
| `GraphicsWindowImpl` | `graphics_window_impl.h:21-66` | GLFW window + 上下文、`m_itemList`(该窗口的 GPUItem 集合)、`m_itemsToDelete`(延迟销毁队列)、`m_interactor`、窗口尺寸/vendor |
| `GPUItemType` | `graphics_gpu_item.h:9-21` | 枚举值直接等于 GL 常量（`kVBO=0x8892` 等），可直接 `(GLenum)` 强转 |
| `GraphicsGPUItem` | `graphics_gpu_item.h:35-60` | 抽象"资源包装"：`unordered_map<GraphicsWindowImpl*, ItemInfo*>` + `create()` + `getOrCreate()` + `clearItem()` |
| `ItemInfo` | `graphics_gpu_item.h:66-82` | 一次 GL 对象：`m_pOwner`、`m_type`、`m_handle`；派生类**构造里创建、析构里销毁** |

### 5.2 多窗口机制

- 每个 `GraphicsWindow` 对应一个独立 GLFW 窗口与 OpenGL 4.3 core 上下文（`graphics_window_impl.cpp:65-131`：4x MSAA 默认、VSync=1、`GL_PRIMITIVE_RESTART_FIXED_INDEX`、`GL_UNPACK_ALIGNMENT=1`）。
- 静态状态（`graphics_window_impl.cpp:250-251`）：
  - `s_pCurrentWindow`：当前上下文所属窗口，`use()`/构造/析构时更新。
  - `s_windowMap`：`unordered_map<const GLFWwindow*, GraphicsWindowImpl*>`，供 GLFW 的 C 回调反查实例（`12-61` 的回调都走它；这也是窗口回调用静态 map 的原因）。
- 同一个 `GraphicsScene` 可被多个窗口绘制（demo 就是这么做的）；`scene.draw()` 以 `GraphicsWindow::currentWindow()` 为目标，用该窗口的 `size()` 设 viewport。因此"多窗口"目前是**资源级**支持，视图（相机）只有一份，两窗口画面一致、仅视口尺寸不同。
- `GraphicsInteractor` 每窗口一个，采集 resize/move/click/drag/scroll；`reset()` 只清 `MouseDragFlag` 以外的标志（`graphics_interactor.cpp:124`），点击只在**松开**时产生，拖拽阈值 5px（`45-68`）。

### 5.3 GPU 资源的创建

`GraphicsGPUItem::getOrCreate(bForceCreate)`（`graphics_gpu_item.cpp:19-48`）：

1. 取 `GraphicsWindowImpl::currentWindow()`；为空则断言 + 警告并返回 `nullptr`（**必须有"当前窗口"才能建 GL 对象**：窗口构造时即成为当前窗口，之后靠 `use()` 切换）。
2. 在 `m_itemList` 里按窗口查；不存在 → `create()`（派生类 new 出对应 `ItemInfo`，构造里 `glGen*`）→ 注册到窗口的 `m_itemList`（`addItem`）→ 记入自身 map。
3. 已存在且 `bForceCreate` → `delete` 旧的（`glDelete*`）后重建；`bForceCreate` 目前只被 `GraphicsPrinter::_use` 用于 program。

### 5.4 销毁顺序（三条路径）

1. **资源包装对象析构**（`graphics_gpu_item.cpp:9-17`）：遍历自身 map → `ItemInfo::m_pOwner=nullptr` → `window->addToDelete(info)` → `window->removeItem(this)`。
   `addToDelete`（`graphics_window_impl.cpp:234`）：若该窗口就是当前窗口 → **立刻 delete**；否则压入 `m_itemsToDelete`，等该窗口下次 `use()` 再删（`164-178`），保证 `glDelete*` 发生在正确上下文里。
2. **窗口析构**（`graphics_window_impl.cpp:133-162`）：
   `use()`（切上下文并清空待删队列）→ 遍历 `m_itemList` 对每个 GPUItem 调 `clearItem(this)`（`graphics_gpu_item.cpp:50`，删掉该窗口的 `ItemInfo` 并在包装对象 map 里 erase）→ 清空集合 → 从 `s_windowMap` 移除 → `glfwDestroyWindow` → 用 `glfwGetCurrentContext()` 重算 `s_pCurrentWindow`（被销毁的上下文已被 GLFW 解除 current，通常置空并 `glfwMakeContextCurrent(0)`）→ **没有窗口时 `glfwTerminate()`**。
3. **重新创建/扩容**：`BufferInfo::setSubData` 容量不足时新建 buffer、`glCopyBufferSubData` 拷旧数据再换句柄（`graphics_buffer.cpp:68-103`）；`TextureInfo::bind` 扩容纹理数组用 `glCopyImageSubData`（`graphics_texture.cpp:279-311`）。这类"句柄替换"发生在 `ItemInfo` 内部。

### 5.5 由此得到的规则/坑

- 一个 `GraphicsGPUItem` 可以比所有窗口活得久（窗口析构时 `clearItem` 会清掉 map 项），但**一个 `ItemInfo` 不能比它的窗口活得久**——它只由窗口或包装类管理，用户不要 `new/delete`。
- 资源是**按窗口各一份**：`GraphicsPrinter`、`GraphicsTexture`、`BufferSet` 等都是与上下文无关的"描述"，真正 GL 句柄在 `ItemInfo` 里。所以同一场景/打印器可安全用于 N 个窗口，代价是 N 份显存。
- 单一"当前窗口"意味着**没有多线程/多上下文并行绘制**；库内无任何锁，所有 GL 调用必须在渲染线程。
- 窗口尺寸为 `{0,0}` 时 `GraphicsScene::draw` 直接返回（`graphics_scene.cpp:212`），最小化窗口不会崩。
- 延迟删除队列只在该窗口再次 `use()` 或析构时清空；若对象先死而窗口长期不再 use，会暂时持有显存。

### 5.6 关键实现位置

| 函数 | 位置 |
|---|---|
| 上下文创建（GLFW/GLAD/回调注册） | `graphics_window_impl.cpp:65` |
| `use()` / `frame()` | `graphics_window_impl.cpp:164` / `180` |
| `addItem` / `removeItem` / `addToDelete` | `graphics_window_impl.cpp:222` / `228` / `234` |
| 窗口析构 | `graphics_window_impl.cpp:133` |
| `getOrCreate` / `clearItem` | `graphics_gpu_item.cpp:19` / `50` |
| `GraphicsWindow::currentWindow` | `graphics_window.cpp:49` |

---

## 6. GraphicsEntity 与 GraphicsScene：多对多 + 批处理

### 6.1 类型与常量

| 名称 | 位置 | 说明 |
|---|---|---|
| `EntityType`（`unsigned int`） | `graphics_entity.h:14` | 类型即"绘制管线键" |
| 内置 ID | `graphics_entity.h:16-26` | `NormalLineID=0`、`NormalFaceID=1`、`NormalLineStripID=2`、`NormalFaceStripID=3`、`NormalPointID=6`、`ScreenTextID=100`、`NormalTextureFaceID_C=21`、`_CN=22`；20/23 是纹理类型区间哨兵 |
| `DirtyType` 位标志 | `graphics_entity.h:34-43` | `Data/Color/Transparency/Matrix/Visible/Font/Image/Texture` |
| `PrimitiveMode` | `graphics_entity.h:51-59` | 值等于 GL 图元常量 |
| `RestartMark = UINT_MAX` | `graphics_entity.h:48` | 图元重启分隔符（每个实体后插一个） |
| `GroupPos{first,second}` | `graphics_entity.h:61-66` | 实体在 manager 中的 `(list 下标, 实体下标)` |
| `EntityProfile` | `graphics_material.h:41-52` | 每实体属性：`baseColor`、`metallic/roughness`、`visible/selectable`、`matrix`、`texture(TextureKey)`、`font`、`custom1/custom2` |
| `TextureKey` / `Font` / 句柄 | `graphics_material.h:17-38` | `ImageHandle`、`TextureHandle`，`InvalidHandle=0`；`Font{name,size}` 用 `name+size` 判等 |

### 6.2 多对多关系

- **Entity → N 个 Scene**：`GraphicsEntity::m_managerList`：`unordered_map<GraphicsEntityManager*, GroupPos>`（`graphics_entity.h:135`）。
- **Scene → N 个 Entity**：`GraphicsEntityManager::m_container`：`unordered_map<EntityType, vector<EntityList>>`（`graphics_entity_manager.h:71-76`）。
- 同一 Entity 不能重复加入**同一个** Scene：`addEntity` 用 `groupPos(this).valid()` 判重（`graphics_entity_manager.cpp:207`）。
- 双向清理：Entity 析构先把 `m_managerList` 拷一份，再逐个 `removeEntity`（`graphics_entity.cpp:56-66`）；EntityManager 析构反过来对每个实体 `eraseGroup(this)`（`graphics_entity_manager.cpp:186-201`），避免悬空。Scene 析构再通知 Printer/Camera 断开（`graphics_scene.cpp:42-63`）。
- Scene 侧其它"一对多"：`m_printerManager` 是 `EntityType → Printer`（每类型一个打印器，同一打印器可服务多个类型/多个场景，引用计数在 `GraphicsPrinter::m_sceneList`，`graphics_printer.cpp:167-197`）；`GraphicsCamera` 同理可被多个 Scene 绑定（`graphics_camera.h:70` 是 set）。

### 6.3 分批策略（决定 draw call 数）

`GraphicsEntityManager::findBestListForEntity`（`graphics_entity_manager.cpp:344-418`）：

| 实体类别 | 分组键 | 依据 |
|---|---|---|
| 文本（`isTextType` → `ScreenTextID`） | `Font`（name+size） | 同一字体共用一张字形纹理数组 |
| 纹理（`isTextureType` → 21/22） | 解析后的 `TextureBinding`（各 slot 的 `TextureHandle`） | 同一组纹理才能一次绑定 |
| 其他 | 不分组，仅按容量 | 只受 `MAX_LIST_ENTITY_NUM = 1000`（`graphics_entity_manager.cpp:11`）限制 |

> 一个 list ≈ 一次 `BufferSet` ≈ 一次 indirect multi-draw（内部再拆成不透明/半透明两条命令）。

### 6.4 脏标记 → 增量更新

`GraphicsEntity::setDirty`（`graphics_entity.cpp:145`）会遍历所有 manager 转发 `dirtyEntity`；`setProfile` 会先做差异比较再置位（`103-133`），其中纹理比较还要区分"只是换了 image（`ImageDirty`）"还是"换了 texture（`TextureDirty`）"。

`GraphicsEntityManager::dirtyEntity`（`graphics_entity_manager.cpp:245-342`）的响应：

| Dirty | 动作 |
|---|---|
| `FontDirty`（文本）或 `TextureDirty`（纹理） | 从原 list 摘除并**重新 add**（可能进入另一个 list） |
| `ImageDirty`（纹理） | 只把 `profileList`/`commandList` 标脏（同纹理不同 slice，不用换 list） |
| `DataDirty` | 若实体在 list 末尾 → `setRebuildStart(pos)`；否则**追加到末尾**并把原位置置空（保证重建是尾部连续区间） |
| `TransparencyDirty` | `commandList` + `profileList`（要在不透明/半透明两趟间搬运） |
| `MatrixDirty` | `matrixList`（只更新 SSBO 中的 model 矩阵） |
| `ColorDirty` | `profileList` |
| `VisibleDirty` | `commandList` |

`EntityList` 的三种增量集合（`graphics_entity_manager.h:34-37`）：`matrixList`、`profileList`、`commandList`，加一个 `rebuildStart` 表示"从该下标起顶点/索引需重建"。`arrange()`（`47`）在"空槽 ≥50 且（≥300 或 ≥总数一半）"时压缩数组；`clean()`（`126`）丢弃 `rebuildStart` 之后的脏项；`generate()`（`141`）重建 `pointSum/indexSum` 前缀和并按需调 `entity->generate()`。

### 6.5 缓冲布局与生成

`GraphicsBufferManager`（`graphics_buffer_manager.cpp`）：

- `accept()`（`55-108`）：按 `(type, listIndex)` 懒创建 `BufferSet`，把 list 的 `rebuildStart`/脏集合转发给各 buffer 的**当前窗口**句柄（`GraphicsBuffer::setRebuildStart/addDirtyList` 内部遍历 `m_itemList`）。
- `generate()`（`110-461`）：取当前窗口所有 `ItemInfo`，按 `rebuildStart` 重建 VBO/EBO/SSBO，按脏集合做局部 `glBufferSubData`，最后重建 DIBO 命令并 `setReady()`。
- `BufferSet`（`graphics_buffer_manager.h:18-24`）：`VAO` + 4×`VBO`（位置/法向/uv/rank）+ `EBO` + `SSBO` + 2×`DIBO`（opaque/trans）。
- 顶点属性固定布局（`graphics_buffer_manager.cpp:205-227` ↔ `resources/shader/normal_input.h`）：

| location | 数据 | 类型 |
|---|---|---|
| 0 | position | vec3 (3 float) |
| 1 | normal | vec3 |
| 2 | uv | vec3（第三分量给文字当 slice 索引用） |
| 3 | rank | ivec2 = `(list 下标, 实体下标)`（shader 目前只用 `.y`） |

- 索引：每个实体后追加 1 个 `RestartMark`（`indexSum[i+1] = indexSum[i] + indexNum + 1`），配合 `GL_PRIMITIVE_RESTART_FIXED_INDEX`，多个实体可合进一次 draw。
- 模板化的数据导出（`graphics_buffer_generator.h`）：`exportVertex`（`30`）、`exportIndex`（`73`，负责加 `pointSum` 偏移并保留 restart）、`exportProfile`（`99`，默认版/纹理版）、`DrawElementsCommand`（`159`，5×uint = 20 字节，直接对应 `glMultiDrawElementsIndirect`）。**新增顶点格式 = 特化这三个模板**。
- `alphaType()`（`graphics_buffer_manager.cpp:22-51`）：文本看 `baseColor.a`，纹理看 image 的 `AlphaType`，决定实体进 opaque 还是 trans 命令；命令按相邻索引连续性合并（`334-447`，注释 TODO 优化）。
- 调用次数：`generate()` 每帧被调用 **两次**（两个 pass 各遍历一次 list），第二趟基本无操作但仍有 `getOrCreate`/取句柄开销。

### 6.6 与 shader 的数据契约（改 C++ 结构必须同步改 shader）

| C++ | shader | 绑定 | 大小 |
|---|---|---|---|
| `NormalGlobalInfo`（`graphics_scene.cpp:18-24`） | `resources/shader/normal_uniform.h` | `std140, binding=0` | 3×mat4 + ivec4；`viewportRenderPass.xy`=窗口尺寸，`.z`=pass 号 |
| `NormalProfileData`（`graphics_buffer_generator.h:92-97`） | `normal_profile.h` | `std430, binding=1` | mat4+vec4×3 = 96B |
| `NormalTextureProfileData`（`graphics_buffer_generator.h:122-129`） | `normal_texture_profile.h` | `std430, binding=1` | + `uvScale1/uvScale2`（`xy` 缩放、`z` slice 下标）=128B |
| 纹理单元 | `normal_texture_input.h` | base=0、normal=1、text=6 | `sampler2DArray` |
| pass 号 | 各 `.frag` 用 `viewportRenderPass.z` 做 `discard` | — | `graphics_scene.cpp:222-228` 用 `offsetof` 写入 |

### 6.7 坑

- `MAX_LIST_ENTITY_NUM=1000`：类型内实体数超过会开新 list，多一份 buffer。
- `DataDirty` 会**重新排序**实体（追加到尾部），依赖实体顺序的逻辑要注意。
- `matrixList/profileList` 是"实体下标"集合，list 压缩/搬移时必须同步清脏（`removeEntity` 里就有 `erase`）。
- 实体 CPU 顶点数据常驻内存（`m_vertex/m_normal/m_uv/m_index`），百万级实体内存压力大（仓库有 `test_100wbox` 分支）。
- Scene 没有"按窗口的视图状态"；`m_globalUbo` 每帧 `setData` 重新分配（`graphics_scene.cpp:412-416`）。
- `GraphicsScene::draw` 里 `m_printerManager[type]` 用的是 `operator[]`，缺打印器会**插入空项**并打 warn。

---

## 7. GraphicsPrinter：对 OpenGL program/shader 的扩展

### 7.1 从"一个 program"到"一条管线集合"

| 层 | 类型 | 位置 | 职责 |
|---|---|---|---|
| 原语 | `GraphicsShader` | `graphics_shader_program.h:17-30` | 保存源码（来自 `ifstream` 或 string），派生 `ShaderInfo` 里 `glCreateShader` |
| 原语 | `ShaderInfo` | `graphics_shader_program.h:33-48` | `compile()`（`graphics_shader_program.cpp:99`）、`m_dirty` |
| 原语 | `GraphicsProgram` | `graphics_shader_program.h:53-66` | 程序包装，`get()` 取当前窗口 `ProgramInfo`，`setDirty` 广播到所有窗口 |
| 原语 | `ProgramInfo` | `graphics_shader_program.h:69-85` | `glCreateProgram` / `link()` / `use()` |
| 扩展 | `GraphicsPrinter` | `graphics_printer.h:27-78` | **多个** `GraphicsProgram` + **多个** `GraphicsShader`；管线选择、GL 状态切换、脏重链接、绘制派发、与 Scene 的注册关系 |
| 派生 | `GraphicsNormalPrinter` | `graphics_printer.h:82-90` | 单 program，锁定 `addProgram` |

### 7.2 关键机制

- `PrintPipeline`（`graphics_printer.h:11-12`）：`NormalOpaquePipeline=0`、`NormalTransPipeline=1`，本质是"pass 编号"；用户可自定义，但**当前缓冲层硬编码只有 2 个命令槽**（`NormalCommandNum=2`，`graphics_buffer_manager.h:28`），要加第 3 条管线必须同时改 `BufferSet.pDibos`、命令生成与 alpha 分类。
- `use(pipe)` 纯虚：派生类负责 `glUseProgram` + 该管线的 GL 状态（`GraphicsNormalPrinter::use` 在 `graphics_printer.cpp:204-236`：program 不存在或脏时走 `_use`，否则直接 `ProgramInfo::use`）。
- `_use(program, shaders)`（`graphics_printer.cpp:63-90`）：`getOrCreate(true)` **强制重建** program → 对每个 shader `getOrCreate()`，脏则 `compile()` → `glAttachShader` → `link()` → `use()` → 清脏。即"重链接 = 新 program 对象"，句柄会变。
- `_updateReady()`（`92-120`）：至少 1 个 program、≥2 个 shader，且同时含 vertex+fragment 才算 ready；`m_ready` 一旦为真不再回退。
- `draw(mode,num)`（`37-41`）：函数指针 `m_drawFunc` 二选一：
  - `_drawAdvance`（`134`）：`glMultiDrawElementsIndirect`，DIBO 已绑定，`num` 条命令一次提交。
  - `_drawLegacy`（`139`）：`setCompatible(true)` 时启用；把 DIBO 回读到 CPU，再逐条 `glDrawElements`。
- 兼容模式由 Scene 每次绘制自动判定：`vendor` 含 `"Intel"` 即走 legacy（`graphics_scene.cpp:247`）。
- 与 Scene 的双向关系：Scene 持有 `EntityType → Printer`；Printer 持有 `Scene → 引用计数`，析构时主动从所有 Scene 摘除（`graphics_printer.cpp:11-21`）。
- `GraphicsPrinter` 自身**不持有 GL 对象**，program/shader 都是 GPUItem，因此一个 printer 可跨窗口/跨场景复用。

### 7.3 新增一条渲染管线的步骤

1. 派生 `GraphicsPrinter`，构造函数里 `addProgram()` + 若干 `addShader()`。
2. 实现 `use(pipe)`：按 pipe 选 program、设 GL 状态（深度/混合/剔除等）。
3. 若需要新图元/新属性布局：特化 `exportVertex/exportIndex/exportProfile`，可能要派生 `GraphicsBufferManager`。
4. 新 `EntityType` 用 `GraphicsEntity::registerType(type, PrimitiveMode)` 注册（`graphics_entity.cpp:160`，静态 map 默认已含内置类型 `182-191`）。
5. `scene.addPrinter(printer, type)`；shader 侧按第 6.6 节绑定点写。

---

## 8. GraphicsFontManager：文字注册与绘制流程

### 8.1 类型

| 类型 | 位置 | 说明 |
|---|---|---|
| `GraphicsFontManager`（单例） | `graphics_font_manager.h:24-41` | 对外 4 个接口：`loadFontFile/prepare/queryFont/queryStringVertex` |
| `FontInfo` | `graphics_font_manager.h:13-15` | 只有 `const GraphicsTexture* pTexture` |
| `StringVertex` | `graphics_font_manager.h:17-22` | `vertex/normal/uv/index` 四个数组，直接搬进 `GraphicsEntity` |
| `GraphicsFontManagerImpl` | `graphics_font_manager.cpp:435-446` | pImpl：`FontManager`（ttf 文件缓存）+ `TextManager`（按 Font 的字形图集） |
| `FontManager` | `graphics_font_manager.cpp:20-27` | `name → stbtt_fontinfo`，`data` 自己 `new[]`，析构统一释放（`272`） |
| `FontData` | `graphics_font_manager.cpp:34-42` | 每 (字体,字号) 一份：`GraphicsTexture`（1024×1024、单通道、多 slice）、`textList`（按 slice 分页的 `stbtt_bakedchar`）、`textMap`（unicode → `(slice, 页内下标)`）、`lastRow`、`ascent/descent/lineGap` |
| `TextManager` | `graphics_font_manager.cpp:51-55` | `std::map<Font, FontData, FontCompare>`（按 name 再按 size 排序） |

### 8.2 注册（加载字体文件）

`loadFontFile(path)` → `FontManager::load`（`281-345`）：

1. 二进制读整个 ttf 到 `new unsigned char[size]`；
2. `stbtt_InitFont`；
3. `findNameFromTTFFile`（`58-102`）：取 name 表的 **full name(4)**，Windows 平台 ID=3，优先 full Unicode、回退 BMP，English(1033)；宽字符按 ascii 去 0 拼接；
4. 以该名字放进 `fontFiles`（重名则释放新内存），返回名字。

**`Font::name` 必须是这个返回的"字体全名"**，不是文件名；`Font::size` 是 `unsigned char`（上限 255），单位为像素高度。

### 8.3 烘焙（注册字形）

`TextManager::generate`（`353-431`）：

1. 首次访问某 Font 时 `initFontData`（`177-204`）：建 `GraphicsTexture`（`setSoftFilter(false)` + `setUseMipmap(false)`），push 一张 1024×1024 **单通道** `BasicImage`（`AlphaType::kPartial`），`lastRow=0`，算好 `ascent/descent/lineGap`。
2. `prepare/queryStringVertex` 先把 utf8 解成 unicode（`utf8ToUnicode`，`106-156`），再用 `collectNew`（`158-175`）剔掉已存在与 `\n`。
3. `bakeFontImage`（`206-270`）：`stbtt_FindGlyphIndex` → `stbtt_GetGlyphHMetrics/BitmapBox` → `stbtt_MakeGlyphBitmap` 逐行排布（1px 间隔，超宽换行）；返回"当前已用到第几行"或负值表示本页放不下。
4. 一页放不下就 `pushImage` 新 slice、`lastRow=0`，继续烘（`419-429`）；成功后 `markImageDirty(slice)` 让纹理在下次 bind 时上传。
5. `prepare(font, texts)`（`484-515`）是"预烘焙"入口，**当前仓库无调用者**；实际路径是绘制时懒烘焙。

### 8.4 组顶点与绘制

- `queryStringVertex(font, texts)`（`543-650`）：对每个字符从 `textMap` 取 `stbtt_bakedchar`，按 `xoff/yoff/xadvance` 生成 2 个三角形（4 顶点），坐标 `(int)(advance+0.5)` 对齐像素；`\n` 只把 `advance.y` 加 `lineGap`；`uv` 是 `(x0..x1)/1024, (y0..y1)/1024`，**`uv.z` 存 slice 下标**。
- 绘制路径：`SurfTextEntity::generate`（`FXApplication/surface/src/surf_text_item.cpp:28-35`）调上面接口填 `m_vertex` 等；`GraphicsScene::draw` 对 `isTextType` 的 list 调 `queryFont` 取纹理并绑到 `TextTextureUnit(6)`（`graphics_scene.cpp:259-276`）。
- 文本 list 按 Font 分组，所以一个 list 只需绑定一张纹理数组；shader 为 `resources/shader/normal_screen_text.{vert,frag}`：
  - vert：`model`（来自 SSBO，`SurfEntity` 用屏幕平移矩阵改写）、`custom1.x` 当深度、`viewportRenderPass.xy` 做像素→NDC；
  - frag：`binding=6` 的 `sampler2DArray`，用 `r` 通道 × `aColor.a` 当 alpha，并按 pass 号 `discard`。
- 注意：字号变化 = 新 `FontData` = 新纹理；`FontData` 只增不减（无淘汰），字号/字体种类多时显存持续增长。

---

## 9. GraphicsTextureManager：纹理注册与绘制流程

### 9.1 类型

| 类型 | 位置 | 说明 |
|---|---|---|
| `GraphicsTextureManager`（单例） | `graphics_texture_manager.h:26-68` | 全局图像池 + 纹理数组池 |
| `ImageBlock` / `TextureBlock` | `graphics_texture_manager.h:15-24` | 查询结果：`pImage`、`scale(uv 缩放)`、`slice`、`textureHandle` / `pTexture` |
| `ImageData` | `graphics_texture_manager.h:51-56` | `BasicImage` + 所属 texture + slice + scale |
| `TextureData` | `graphics_texture_manager.h:61-64` | `GraphicsTexture` + 空闲 slice 列表 |
| `GraphicsTexture` | `graphics_texture.h:112-127` | 2D array 纹理的 CPU 侧：`pushImage/popImage/setImage/markImageDirty` |
| `TextureInfo` | `graphics_texture.h:130-155` | 每窗口 GL 纹理；`bind(unit)` 时做上传/mipmap/参数更新 |

### 9.2 注册流程（`registerImage`，`graphics_texture_manager.cpp:87-166`）

1. 校验：图像有效、宽高 ≤1024、通道 ≤4；失败返回 `InvalidHandle`。
2. `calculateLevel`（`18-29`）：按长边落入 `{64,256,512,1024}` 四档（`TEXTURE_LEVEL_NUM`，`13-15`）。
3. `fillImage`（`36-77`）：把图**边缘复制填充**到"档位边长 × 档位边长"的正方形（右/下补边），并算出 `scale = 原始尺寸 / 档位尺寸`（供 shader 乘 uv）。
4. `findBestTexture(level, channels)`（`410-445`）：key = `(channels<<8)|level`（`calculateKey`，`31`）；在同 key 的纹理数组里找"有空闲 slice"或"深度未达上限"的，否则新建一个 `GraphicsTexture`（软过滤 + mipmap）。深度上限 `MAX_TEXTURE_DEPTH = {256,256,256,128}`。
5. 分配 slice：优先 `freeList` → `setImage`；否则 `pushImage`（新 slice 追加到纹理数组末尾）。
6. 图像入池：复用 `m_freeList` 或 `emplace_back`，记录 `(image, texture, slice, scale)`，返回**池下标即 `ImageHandle`**。

> 关键点：注册只写 CPU 池，**不创建 GL 纹理**；GL 对象在某个窗口首次 `bind` 时才创建。所以可以在创建窗口之前注册图片/字体。

### 9.3 查询与释放

- `query(ImageHandle, ImageBlock&)` / `query(ImageHandle, TextureHandle&)`：`InvalidHandle` 时**读取 0 号槽（默认棋盘格图）并返回 false**——这是"未设置纹理也安全"的兜底（`262-305`；`addDefaultImage` 在 `323-408` 造 64×64 棋盘并占 0 号 image/texture）。
- `query(TextureHandle, TextureBlock&)`（`307-316`）：取 `GraphicsTexture*` 给绘制阶段 bind。
- `unregisterImage`（`218-250`）：把 slice 还给 `TextureData::freeList`、清空 ImageData、handle 进 `m_freeList`；**不立即清纹理内容**（复用前旧像素可能短暂可见）。

### 9.4 上传与绑定（`TextureInfo::bind`，`graphics_texture.cpp:242-345`）

1. `glActiveTexture` + `glBindTexture(GL_TEXTURE_2D_ARRAY)`。
2. 若 owner 无数据（`depth==0`）→ 清脏返回。
3. 首次（`m_textureDepth==0`）：`glTexStorage3D` 分配不可变存储（mip 层数 `max(1, floor(log2(max(w,h))-2))`），逐 slice `glTexSubImage3D`。
4. 需要扩容（新 slice 超出已分配深度）：新建纹理、`glTexStorage3D`、把**未脏**的旧 slice 用 `glCopyImageSubData` 拷过去、上传脏 slice、删旧纹理、换 `m_handle`。
5. 否则只对脏 slice `glTexSubImage3D`。
6. mipmap：脏 slice ≥10 张，或距上次脏超过 10 帧（`MIPMAP_UPDATE_THRESHOLD/DELAY`，`graphics_texture.cpp:10-11`）才 `glGenerateMipmap`，避免每个字形都重建。
7. `updateParam`（`375-390`）：`REPEAT` 环绕 + 软过滤(`LINEAR`)/硬过滤(`NEAREST`) + mipmap 组合。

### 9.5 绘制侧绑定

`GraphicsScene::draw`（`graphics_scene.cpp:277-300`）对 `isTextureType` 的 list：`BaseColorTextureSlot → BaseColorTextureUnit(0)`、`NormalTextureSlot → NormalTextureUnit(1)`；同一 list 纹理一致（分组保证），所以每 list 只绑一次。UV 缩放与 slice 不通过 uniform，而是由 `exportProfile` 写进 SSBO 的 `uvScale1/uvScale2`（`graphics_buffer_generator.h:145-151`），shader 里 `vec3(aUv.xy * uvScale.xy, uvScale.z)`（见 `normal_world_texture_c*.vert`）。

### 9.6 限制

- 单图最大 1024×1024，通道数只支持 1/3/4（`translate`，`graphics_texture.cpp:13-35`）；同数组所有 slice 必须同尺寸/同通道。
- 纹理数组只增不减，槽位复用靠 `freeList`；大量临时图片会耗尽深度（每档 128~256 层）。
- 软/硬过滤与 mipmap 是**纹理级**开关（`GraphicsTextureBase`），修改会通知所有窗口的 `TextureInfo`。

---

## 10. FXApplication：上层封装

### 10.1 FXLogic（`FXApplication/logic`）

| 类型 | 位置 | 职责 |
|---|---|---|
| `LogicCamera` | `logic_camera.h:13-40` | 持一个 `GraphicsCamera` + 一个 `const GraphicsWindow*`（取 Interactor），提供缩放速度/范围、旋转速度；`process()` 纯虚 |
| `LogicObserveCamera` | `logic_camera.h:43-67` | 具体相机：滚轮缩放（透视下改距离、正交下改 extent）、右键旋转（绕观察中心、世界轴旋转）、中键平移、窗口 resize 同步宽高比、正交/透视切换、`observe(box)` 依包围盒自动摆位、`fit(box)` 只调近远平面 |

实现位置：构造 `logic_camera.cpp:77`、`process` `108`、`setOrtho/setPerspective` `256/267`、`observe` `292`、`fit` `416`。

要点：`observe()` 把包围盒 8 角投影到以 `lookAt` 为中心的虚拟平面，按视口宽高比留 1.2 倍边距反推相机位置；近远平面目前固定 `0.1/1e4`（`logic_camera.cpp:392` 有 `TODO 精细化 near far`，`453/458` 是注释掉的尝试）。`LogicCamera` 只是"逻辑相机"，与 `GraphicsScene::bindCamera` 的 `GraphicsCamera` 是组合关系（`camera.get()` 取内层）。

### 10.2 FXSurface（`FXApplication/surface`）

| 类型 | 位置 | 状态/职责 |
|---|---|---|
| `Item`、`SurfItem` | `surf_item.h:8-14` | **空占位类**，只有继承关系，没有任何成员（预留的"UI 元素"层） |
| `EntityBase` | `surf_item.h:17-20` | `GraphicsEntity` 的薄转发构造 |
| `SurfEntity` | `surf_item.h:23-40` | 屏幕空间实体：`setPosition/setDepth`；`profile()` 覆写为"每次调用重建 translate 矩阵 + `custom1.x` 存深度"（`surf_item.cpp:30-35`）；`setPosition` 置 `MatrixDirty`、`setDepth` 置 `ColorDirty` |
| `SurfTextEntity` | `surf_text_item.h:13-25` | `ScreenTextID` 文本实体；`setText` 置 `DataDirty`，`generate()` 从字体管理器取顶点（`surf_text_item.cpp:28-35`） |

约定：Surface 层只提供"屏幕像素坐标 + 深度"的实体，屏幕坐标转换在 shader 里用 `viewportRenderPass.xy` 完成；深度写入 `custom1.x`（`SurfEntity::profile`），所以 shader 必须用 `normal_screen_text.*` 这一类"屏幕管线"。

### 10.3 FXMain 的装配（`FXMain/src/main.cpp`）

- `287-288` 加载两个字体（返回字体全名）；`295` 注册两张图（brick / brick_normal）。
- `297-303` 建两个窗口，各 `use()+frame()` 一次以完成初始化。
- `305-314` 8 个 `Box` 实体（纹理类型 22），profile 里设置两张图。
- `316-355` 5 个 `GraphicsNormalPrinter`：纯色、phong、屏幕文本、单纹理 phong、双纹理+法线贴图 phong。
- `357-367` 一个 `GraphicsScene`：6 个类型各绑一个打印器 + 8 个 Box。
- `369-381` 坐标轴（Line/Face）+ 添加到场景；`383-389` 相机绑定 window1 并 `observe` 包围盒。
- `391-409` 两个 `SurfTextEntity`（FPS/状态栏），`427-484` 每帧拼字符串并 `setText`。
- `417-515` 主循环：`camera.process()` → 更新坐标轴缩放 → 改 Box 可见性 → `window1.use(); scene.draw(); window1.frame()` → 每 60 帧给 window2 画一次。
- 演示了两个重要能力：**一个场景两个窗口**、**同一打印器服务多个 EntityType**。

---

## 11. 典型调用序列（伪代码级）

```text
启动：
  GraphicsFontManager::loadFontFile(...)      // 只读 ttf 到内存，返回字体全名
  GraphicsTextureManager::registerImage(...)  // 只做 CPU 池 + 图像填充
  GraphicsWindow w(...)                        // glfwInit + context + glad + 回调
  w.use()                                      // 设为当前窗口
  派生 printer：addShader(vert/frag)            // 只存源码
  scene.addPrinter(&printer, type)
  scene.addEntity(&entity)                     // 进 EntityList（懒建 BufferSet）
  scene.bindCamera(&camera)

每帧：
  w.use()                                      // 切上下文 + flush 待删对象
  entity.setProfile(...)/setText(...)          // 置脏
  scene.draw()
      generate(): EntityList.arrange/generate → BufferManager.accept
      clear() + bindGlobal()                   // 清屏、UBO(矩阵/viewport)、glViewport
      pass0: printer.use(0) → 绑纹理 → BufferManager.generate → 绑 VAO/EBO/SSBO/DIBO → draw(indirect)
      pass1: 同上去掉 depth mask、开 blend
      unbind()
  w.frame()                                    // swap + interactor.reset + pollEvents
```

---

## 12. 扩展点速查

| 需求 | 做法 | 主要位置 |
|---|---|---|
| 新可绘制物体 | 派生 `GraphicsEntity`，填 `m_vertex/m_normal/m_uv/m_index`，`registerType(type, mode)` | `graphics_entity.h:75`、`graphics_entity.cpp:160` |
| 新图元类型/属性布局 | 特化 `exportVertex/exportIndex/exportProfile`；可能派生 `GraphicsBufferManager` | `graphics_buffer_generator.h:30/73/99`、`graphics_buffer_manager.h:35` |
| 新渲染管线 | 派生 `GraphicsPrinter`，`addProgram/addShader`，实现 `use(pipe)` | `graphics_printer.h:27` |
| 新 pass | 目前只有 2 个命令槽，需改 `NormalCommandNum` + 命令生成 + 着色器 pass 判定 | `graphics_buffer_manager.h:28`、`graphics_buffer_manager.cpp:334` |
| 新纹理流程 | 用 `registerImage` + `TextureKey::setImage`；需要特殊格式则派生 `GraphicsTextureBase` | `graphics_texture_manager.h:26`、`graphics_texture.h:18` |
| 新字体/字号 | `loadFontFile` + `Font{name,size}` + `SurfTextEntity`（或自行 `queryStringVertex`） | `graphics_font_manager.h:24` |
| 自定义绘制顺序 | 派生 `GraphicsScene`，覆写 `draw/clear/bindGlobal/unbind` | `graphics_scene.h:20` |
| 自定义实体管理/分批 | 派生 `GraphicsEntityManager` | `graphics_entity_manager.h:53` |

---

## 13. 已知限制、坑与 TODO

**代码里的 TODO**

- `graphics_interactor.h:89-90`：事件解析、键盘支持未做（目前只有鼠标）。
- `graphics_buffer_manager.cpp:238`："特殊类型改为模板"（profile 导出靠 `isTextureType` 分支）。
- `graphics_buffer_manager.cpp:333`：命令重建"有脏就全量"，待优化。
- `graphics_texture_manager.cpp:132`：texture 中 `reference` 是否可为 true（未决）。
- `logic_camera.cpp:392`：`TODO 精细化 near far`（同文件 `453/458` 有被注释掉的近远平面尝试）。

**推得的限制/坑**

1. 所有 GPU 操作必须在"当前窗口"上下文、渲染线程内；库内无锁。`getOrCreate` 在无窗口时断言失败并返回 nullptr，调用方若不判空可能崩。
2. 一个场景只有 0/1 个相机；一个类型只有 1 个打印器；相机与打印器可被多场景共享（引用计数）。
3. 多窗口是资源级支持：同一场景在两窗口画面相同（只有 viewport 不同）；要"每窗口不同视图"需每窗口各自 Scene/Camera。
4. 实体 CPU 数据常驻；每个窗口一份显存；纹理数组与字形图集只扩不缩（slice/句柄可复用，但池容量不回收）。
5. 文本：`Font::size` 是 `unsigned char`；字体名必须用 `loadFontFile` 返回值；同字号不同字体 = 不同纹理。
6. `DEPLOY` 不随 `FXMain` 自动执行；`image/` 不部署；shader 片段展开是"对 bin 副本原地改写"。
7. Debug/Release 行为有差异：shader 编译/链接日志、`glGetError` 断言只在 Debug。
8. MinGW 下 `-mwindows` 无控制台，`BasicLog` 输出看不到。
9. `GraphicsNormalPrinter` 只有一个 program；两趟 pass 靠"命令列表划分 + 着色器内 `viewportRenderPass.z` 判定"实现，不是两套 program。纯色/phong 这类不透明着色器没有 discard，靠命令列表保证不会重复绘制半透明实体。
10. 代码大量 `friend`：`GraphicsScene` 直接读写 `GraphicsEntityManager::m_container`、`GraphicsWindowImpl` 直接调 `GraphicsGPUItem::clearItem`，扩展时注意别复制这种耦合。

---

## 14. 关键文件索引

| 文件 | 先看这里 |
|---|---|
| `FXGraphics/src/graphics_window_impl.cpp` | `65` 构造/上下文、`133` 析构、`164` `use()`（延迟删除）、`234` `addToDelete` |
| `FXGraphics/src/graphics_gpu_item.cpp` | `19` `getOrCreate`、`50` `clearItem`、`9` 析构 |
| `FXGraphics/src/graphics_scene.cpp` | `197` `draw`、`222` 两趟绘制内部 lambda、`344` `generate`、`392` `bindGlobal` |
| `FXGraphics/src/graphics_entity_manager.cpp` | `47` `arrange`、`141` `generate`、`245` `dirtyEntity`、`344` `findBestListForEntity` |
| `FXGraphics/src/graphics_buffer_manager.cpp` | `55` `accept`、`110` `generate`（VBO/EBO/SSBO/DIBO 全流程）、`334` 命令生成 |
| `FXGraphics/src/graphics_printer.cpp` | `63` `_use`（重链接）、`134` indirect、`139` legacy、`204` `GraphicsNormalPrinter::use` |
| `FXGraphics/src/graphics_font_manager.cpp` | `281` 加载 ttf、`353` 烘焙、`484/517/543` prepare/queryFont/queryStringVertex |
| `FXGraphics/src/graphics_texture_manager.cpp` | `87` 注册、`323` 默认图、`410` 选纹理、`262` 查询 |
| `FXGraphics/src/graphics_texture.cpp` | `242` `bind`（上传/扩容/mipmap）、`118` `pushImage` |
| `FXGraphics/src/graphics_buffer.cpp` | `68` `setSubData`（扩容/拷贝） |
| `FXGraphics/src/graphics_camera.cpp` | `222` `updateMatrix`（正交/透视） |
| `FXApplication/logic/src/logic_camera.cpp` | `108` 鼠标交互、`292` `observe` |
| `FXApplication/surface/src/surf_item.cpp` | `30` `SurfEntity::profile`（屏幕坐标矩阵 + 深度） |
| `FXMain/src/main.cpp` | `285` `main`、`417` 主循环（标准用法示例） |
| `resources/shader/expandw.cpp` | `204` `#include` 行替换、`340` 入口 |
| `resources/DEPLOY/CmakeLists.txt` | `10-18` 部署命令 |

---

## 15. 待确认（下次会话可向作者确认）

1. `FXApplication/surface` 的 `Item`/`SurfItem` 是否规划为 UI 控件层（当前完全空）？若是，`SurfTextEntity` 之外还缺什么？
2. 是否计划支持 >2 条渲染管线 / 多 render pass（当前 `NormalCommandNum=2` 硬编码）？
3. `bin/<Config>/image` 是否要纳入 `DEPLOY`（目前手工拷贝）？
4. `GraphicsFontManager::prepare` 预烘焙是否还有使用计划（当前无调用者）？
5. 是否需要把"每窗口不同视图/多相机"列入路线图？
