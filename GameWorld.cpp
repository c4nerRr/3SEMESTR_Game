//
// Created by c4ner on 10/4/2026.
//

#include "GameWorld.h"
#include <cfloat>
#include "IUpdatable.h"
#include <cmath>

GameWorld::GameWorld() = default;

GameWorld::~GameWorld() = default;

void GameWorld::AddObject(std::unique_ptr<IGameObject> obj) {
    _pendingObjects.push_back(std::move(obj));

}

void GameWorld::Update(float deltaTime) {

    if ()

    for (auto* obj : _updatedObjects) {
       obj->Update(deltaTime);
    }
}

void GameWorld::Destroy() {
    if (!_needsCleanup) {
        return;
    }
    std::erase_if(_updatedObjects, [](IUpdatable* obj) {
        return dynamic_cast<IGameObject*>(obj)->IsDestroyed();
    });
    std::erase_if(_renderObjects, [](IDrawable* obj ) {
        return dynamic_cast<IGameObject*>(obj)->IsDestroyed();
    });
    std::erase_if(_gameObjectsALL, [](const std::unique_ptr<IGameObject>& obj) {
        return obj->IsDestroyed();
    });
}

void GameWorld::SetTarget(Target *target_) {
    _target = target_;
}

void GameWorld::ApplyChanges() {
    for (auto& obj : _pendingObjects) {
        if (auto upd = dynamic_cast<IUpdatable*>(obj.get())) {
            _updatedObjects.push_back(upd);
        }

        if (auto draw = dynamic_cast<IDrawable*>(obj.get())) {
            auto a = draw->GetBounds();
            int x = static_cast<int>(std::floor(a.min.x/CELL_SIZE));
            int y = static_cast<int>(std::floor(a.min.y/CELL_SIZE));
            int z = static_cast<int>(std::floor(a.min.z/CELL_SIZE));

            int X = static_cast<int>(std::floor(a.max.x/CELL_SIZE));
            int Y = static_cast<int>(std::floor(a.max.y/CELL_SIZE));
            int Z = static_cast<int>(std::floor(a.max.z/CELL_SIZE));

            for (int minX = x; minX <= X + CELL_SIZE; minX++) {
                for (int minY = y; minY <= Y + CELL_SIZE; minY++) {
                    for (int minZ = z; minZ <= Z + CELL_SIZE; minZ++) {
                        _grip[{minX, minY, minZ}].push_back(obj.get());
                    }
                }
            }

            _renderObjects.push_back(draw);
        }
        _gameObjectsALL.push_back(std::move(obj));
    }
    _pendingObjects.clear();
    Destroy();
}

GameWorld::HitResult GameWorld::GetClosestCollision(const Ray &ray)  {
    HitResult result{};
    result.collision = { false }; //closest
    result.collision.distance = FLT_MAX;
    result.gameObject = nullptr;

    for (auto& objPTR : _gameObjectsALL)
        {
        auto drawableObj = dynamic_cast<IDrawable*>(objPTR.get());
        if (drawableObj) {
            RayCollision hit = GetRayCollisionBox(ray, drawableObj->GetBounds());

            if (hit.hit == true && hit.distance < result.collision.distance)
            {
                result.collision = hit;
                result.gameObject = objPTR.get();
            }
          }
        }
    return result;
}

const std::vector<std::unique_ptr<IGameObject>>& GameWorld::GetAllObjects() const {
    return _gameObjectsALL;
}

const std::vector<IDrawable *> & GameWorld::GetRenderables() const {
    return _renderObjects;
}

void GameWorld::DestroyObjects(IGameObject *obj) {
    if (obj) {
        obj->MarkAsDestroyed();
        _needsCleanup = true;
    }
}