#pragma once

#include <deki/Engine.h>

namespace DekiRendering
{
class CameraComponent;
}

// Finding the camera a scene is drawn through.
namespace CameraSearch
{

// The first camera on `object` or anywhere under it, depth first.
DekiRendering::CameraComponent* FindIn(Deki::Object& object);

// The camera of the scene `object` is in: under its topmost ancestor, which
// is the scene's root whether or not that scene is the engine's root scene.
DekiRendering::CameraComponent* SceneCamera(Deki::Object& object);

// The first camera in the engine's root scene.
DekiRendering::CameraComponent* RootSceneCamera();

}
