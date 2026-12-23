workspace "LE_Engine"
    architecture "x64"
    platforms { "x64" }
    configurations { "Debug", "Release" }
    startproject "LeandroEditor"
    multiprocessorcompile "On"

outputdir = "%{cfg.platform}/%{cfg.buildcfg}"

IncludeDir = {}
IncludeDir["SDL3"]          = "%{wks.location}/vendor/SDL3/include"
IncludeDir["Lua"]           = "%{wks.location}/vendor/Lua/include"
IncludeDir["Jolt"]          = "%{wks.location}/vendor/JoltPhysics/include"
IncludeDir["ImGui"]         = "%{wks.location}/vendor/ImGui/imgui"
IncludeDir["ImGuiBackends"] = "%{wks.location}/vendor/ImGui/imgui/backends"
IncludeDir["ImGuizmo"]      = "%{wks.location}/vendor/ImGuizmo"
IncludeDir["glm"]           = "%{wks.location}/vendor/glm"
IncludeDir["spdlog"]        = "%{wks.location}/vendor/spdlog/include"
IncludeDir["entt"]          = "%{wks.location}/vendor/entt"
IncludeDir["sol"]           = "%{wks.location}/vendor/sol"
IncludeDir["nlohmann"]      = "%{wks.location}/vendor/nlohmann"
IncludeDir["stb_image"]     = "%{wks.location}/vendor/stb_image"
IncludeDir["tinygltf"]      = "%{wks.location}/vendor/tinygltf"
IncludeDir["VulkanSDK"]     = "$(VULKAN_SDK)/Include"

LibraryDir = {}
LibraryDir["SDL3"]      = "%{wks.location}/vendor/SDL3/lib/%{cfg.buildcfg}"
LibraryDir["Lua"]       = "%{wks.location}/vendor/Lua/lib/%{cfg.buildcfg}"
LibraryDir["Jolt"]      = "%{wks.location}/vendor/JoltPhysics/lib/%{cfg.buildcfg}"
LibraryDir["VulkanSDK"] = "$(VULKAN_SDK)/Lib"

-- ============================================================================
-- Projeto estático para ImGui + ImGuizmo (evita recompilar junto com a Engine)
-- ============================================================================
group "Dependencies"
project "ImGui"
    location "vendor/ImGui"
    kind "StaticLib"
    language "C++"
    cppdialect "C++20"
    staticruntime "Off"

    targetdir ("%{wks.location}/bin/" .. outputdir)
    objdir ("%{wks.location}/bin-int/" .. outputdir .. "/%{prj.name}")

    files
    {
        "vendor/ImGui/imgui/imconfig.h",
        "vendor/ImGui/imgui/imgui.h",
        "vendor/ImGui/imgui/imgui.cpp",
        "vendor/ImGui/imgui/imgui_demo.cpp",
        "vendor/ImGui/imgui/imgui_draw.cpp",
        "vendor/ImGui/imgui/imgui_internal.h",
        "vendor/ImGui/imgui/imgui_tables.cpp",
        "vendor/ImGui/imgui/imgui_widgets.cpp",
        "vendor/ImGui/imgui/imstb_rectpack.h",
        "vendor/ImGui/imgui/imstb_textedit.h",
        "vendor/ImGui/imgui/imstb_truetype.h",
        "vendor/ImGui/imgui/backends/imgui_impl_sdl3.h",
        "vendor/ImGui/imgui/backends/imgui_impl_sdl3.cpp",
        "vendor/ImGui/imgui/backends/imgui_impl_sdlgpu3.h",
        "vendor/ImGui/imgui/backends/imgui_impl_sdlgpu3.cpp",
        "vendor/ImGuizmo/ImGuizmo.h",
        "vendor/ImGuizmo/ImGuizmo.cpp"
    }

    includedirs
    {
        "%{IncludeDir.ImGui}",
        "%{IncludeDir.ImGuiBackends}",
        "%{IncludeDir.ImGuizmo}",
        "%{IncludeDir.SDL3}"
    }

    filter "system:windows"
        systemversion "latest"
        buildoptions { "/utf-8" }

    filter "configurations:Debug"
        runtime "Debug"
        symbols "On"

    filter "configurations:Release"
        runtime "Release"
        optimize "On"
group ""

-- ============================================================================
-- LeandroEngine (StaticLib)
-- ============================================================================
project "LeandroEngine"
    location "LeandroEngine"
    kind "StaticLib"
    language "C++"
    cppdialect "C++20"
    staticruntime "Off"

    targetdir ("%{wks.location}/bin/" .. outputdir)
    objdir ("%{wks.location}/bin-int/" .. outputdir .. "/%{prj.name}")

    files
    {
        "LeandroEngine/src/**.h",
        "LeandroEngine/src/**.hpp",
        "LeandroEngine/src/**.cpp",
        "vendor/tinygltf/tiny_gltf_v3.c"
    }

    includedirs
    {
        "LeandroEngine/src",
        "%{IncludeDir.SDL3}",
        "%{IncludeDir.Lua}",
        "%{IncludeDir.Jolt}",
        "%{IncludeDir.ImGui}",
        "%{IncludeDir.ImGuiBackends}",
        "%{IncludeDir.ImGuizmo}",
        "%{IncludeDir.glm}",
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.entt}",
        "%{IncludeDir.sol}",
        "%{IncludeDir.nlohmann}",
        "%{IncludeDir.stb_image}",
        "%{IncludeDir.tinygltf}",
        "%{IncludeDir.VulkanSDK}"
    }

    defines
    {
        "_CONSOLE",
        "TINYGLTF3_ENABLE_FS",
        "_CRT_SECURE_NO_WARNINGS",
        "JPH_FLOATING_POINT_EXCEPTIONS_ENABLED",
        "JPH_OBJECT_LAYER_BITS=16",
        "JPH_USE_DX12",
        "JPH_USE_VK",
        "JPH_USE_CPU_COMPUTE",
        "JPH_DEBUG_RENDERER",
        "JPH_PROFILE_ENABLED",
        "JPH_OBJECT_STREAM",
        "JPH_USE_AVX2",
        "JPH_USE_AVX",
        "JPH_USE_SSE4_1",
        "JPH_USE_SSE4_2",
        "JPH_USE_LZCNT",
        "JPH_USE_TZCNT",
        "JPH_USE_F16C",
        "JPH_USE_FMADD"
    }

    vectorextensions "AVX2"
    floatingpoint "Default" -- /fp:precise (exigido pela Jolt)

    filter "system:windows"
        systemversion "latest"
        buildoptions { "/utf-8", "/bigobj" }

    filter "configurations:Debug"
        defines { "_DEBUG", "JPH_DEBUG" }
        runtime "Debug"
        symbols "On"

    filter "configurations:Release"
        defines { "NDEBUG" }
        runtime "Release"
        optimize "On"

-- ============================================================================
-- LeandroEditor (ConsoleApp)
-- ============================================================================
project "LeandroEditor"
    location "LeandroEditor"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++20"
    staticruntime "Off"

    targetdir ("%{wks.location}/bin/" .. outputdir)
    objdir ("%{wks.location}/bin-int/" .. outputdir .. "/%{prj.name}")
    debugdir "%{prj.location}" -- mantém ./Assets/ funcionando no Debug

    files
    {
        "LeandroEditor/src/**.h",
        "LeandroEditor/src/**.hpp",
        "LeandroEditor/src/**.cpp"
    }

    includedirs
    {
        "LeandroEditor/src",
        "LeandroEngine/src",
        "%{IncludeDir.SDL3}",
        "%{IncludeDir.Lua}",
        "%{IncludeDir.Jolt}",
        "%{IncludeDir.ImGui}",
        "%{IncludeDir.ImGuiBackends}",
        "%{IncludeDir.ImGuizmo}",
        "%{IncludeDir.glm}",
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.entt}",
        "%{IncludeDir.sol}",
        "%{IncludeDir.nlohmann}",
        "%{IncludeDir.stb_image}",
        "%{IncludeDir.tinygltf}",
        "%{IncludeDir.VulkanSDK}"
    }

    libdirs
    {
        "%{LibraryDir.SDL3}",
        "%{LibraryDir.Lua}",
        "%{LibraryDir.Jolt}",
        "%{LibraryDir.VulkanSDK}"
    }

    links
    {
        "LeandroEngine",
        "ImGui",
        "SDL3",
        "Lua",
        "shaderc_shared"
    }

    defines
    {
        "_CONSOLE"
    }

    postbuildcommands
    {
        'if exist "%{wks.location}\\vendor\\SDL3\\lib\\%{cfg.buildcfg}\\SDL3.dll" copy /Y "%{wks.location}\\vendor\\SDL3\\lib\\%{cfg.buildcfg}\\SDL3.dll" "%{cfg.targetdir}"'
    }

    filter "system:windows"
        systemversion "latest"
        buildoptions { "/utf-8" }

    filter "configurations:Debug"
        defines { "_DEBUG" }
        runtime "Debug"
        symbols "On"
        links { "Joltd" }

    filter "configurations:Release"
        defines { "NDEBUG" }
        runtime "Release"
        optimize "On"
        links { "Jolt" }