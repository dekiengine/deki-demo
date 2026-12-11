#include "common/CameraSearch.h"

#include "CameraComponent.h"

#include <deki/Scene.h>

namespace CameraSearch
{

DekiRendering::CameraComponent* FindIn(Deki::Object& object)
{
    if (auto* camera = object.GetComponent<DekiRendering::CameraComponent>())
    {
        return camera;
    }
    for (Deki::Object* child : object.GetChildren())
    {
        if (auto* camera = FindIn(*child))
        {
            return camera;
        }
    }
    return nullptr;
}

DekiRendering::CameraComponent* SceneCamera(Deki::Object& object)
{
    Deki::Object* root = &object;
    while (root->GetParent())
    {
        root = root->GetParent();
    }
    return FindIn(*root);
}

DekiRendering::CameraComponent* RootSceneCamera()
{
    Deki::Scene* scene = Deki::Engine::GetInstance().GetRootScene();
    if (!scene)
    {
        return nullptr;
    }
    for (Deki::Object* object : scene->GetObjects())
    {
        if (auto* camera = FindIn(*object))
        {
            return camera;
        }
    }
    return nullptr;
}

}
