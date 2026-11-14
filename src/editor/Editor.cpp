#include "engine/Core.h"
#include "engine/Log.h"
#include "engine/VulkanDevice.h"
#include "engine/Renderer.h"
#include "engine/ImGuiManager.h"
#include "Camera.h"
#include "RegistryViewer.h"
#include "EntityViewer.h"
#include "AssetViewer.h"
#include "AnimationEditor.h"
#include "JoltColliderDebugDrawSystem.h"
#include "ViewportGizmoSystem.h"
#include "NameComponent.h"
#include "SunlightComponent.h"
#include "VelocityIntegrationSystem.h"
#include "JoltPhysicsSystem.h"
#include <algorithm>

int main() {
    ENGINE_LOG_INFO("Editor starting.");
    Engine::Core core;
    core.SetEngineRoot("../../..");
    core.SetProjectRoot("../../..");
    core.SetRetainCpuMeshPickingData(true);
    core.Init();

    std::vector<std::shared_ptr<MeshAsset>> meshes;
    //meshes = core.LoadGltfMeshes(&core, "assets/DamagedHelmet.gltf").value();
    auto& registry = core.GetRegistry();

    // Advance ECS transforms before Jolt syncs its kinematic bodies.
    const auto physics = std::find_if(core._systems.begin(), core._systems.end(), [](const auto& system) {
        return dynamic_cast<Engine::JoltPhysicsSystem*>(system.get()) != nullptr;
    });
    core._systems.insert(physics, std::make_unique<VelocityIntegrationSystem>(registry, &core));

    auto editorCameraEntity = registry.create();
    auto& editorCameraTransform = registry.emplace<Transform>(editorCameraEntity);
    editorCameraTransform.position = { 0.0f, 0.0f, 10.0f };
    registry.emplace<Camera>(editorCameraEntity);
    registry.emplace<ActiveCameraTag>(editorCameraEntity);
    registry.emplace<Engine::CoreOwnedTag>(editorCameraEntity);
    registry.emplace<NameComponent>(editorCameraEntity, "Editor Camera");

    core._systems.push_back(std::make_unique<ImGuiManager>(registry, &core));

    core._systems.push_back(std::make_unique<ViewportGizmoSystem>(registry, core));

    auto registryViewer = std::make_unique<RegistryViewer>(registry, &core);
    auto* registryViewerPtr = registryViewer.get();
    core._systems.push_back(std::move(registryViewer));

    core._systems.push_back(std::make_unique<EntityViewer>(registry, registryViewerPtr, &core));
    core._systems.push_back(std::make_unique<AnimationEditor>(registry, registryViewerPtr));
    core._systems.push_back(std::make_unique<AssetViewer>(registry, &core, registryViewerPtr));
    core._systems.push_back(std::make_unique<JoltColliderDebugDrawSystem>(registry));

    auto meshEntity = registry.create();
    //registry.emplace<MeshComponent>(meshEntity, meshes[0]);
    auto transform = Transform();
    transform.position = glm::vec3 {0.0f, 0.0f, 0.0f};
    //transform.scale = glm::vec3 {10.0f, 10.0f, 10.0f};
    registry.emplace<Transform>(meshEntity, transform);
    registry.emplace<SingleRenderTag>(meshEntity);
    auto nameComponent = NameComponent("Helmet");
    registry.emplace<NameComponent>(meshEntity, nameComponent);

    // Sunlight
    auto sunEntity = registry.create();
    registry.emplace<Transform>(sunEntity);
    registry.emplace<SunlightComponent>(sunEntity);
    auto sunNameComponent = NameComponent("Sun");
    registry.emplace<NameComponent>(sunEntity, sunNameComponent);


    core.Run();

    ENGINE_LOG_INFO("Editor finished.");
    return 0;
}
