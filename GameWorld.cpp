//
// Created by c4ner on 10/4/2026.
//

#include "GameWorld.h"

#include <algorithm>
#include <cfloat>
#include "IUpdatable.h"
#include <cmath>
#include <ranges>
#include <unordered_set>


GameWorld::GameWorld(PhysicsWorld &physicsWorld) : _phys(physicsWorld) {
}

GameWorld::~GameWorld() {
    for (const auto& link : _physicsLinks) {
        _phys.DestroyBody(link.body); //при видаленні міра видал всі тіла. не потрібно зовні видаляти пов'язані тіла. їх життєвим циклом тут управляє гв
    }
}

void GameWorld::AddObject(std::unique_ptr<IGameObject> obj) {
    _pendingObjects.push_back(std::move(obj));

}

void GameWorld::Update(const float deltaTime) {
    for (auto* obj : _updatedObjects) {
            auto* base = dynamic_cast<IGameObject*>(obj);

            if (base && base->IsActive() && !base->IsDestroyed()) {
                obj->Update(deltaTime); //двігать ворога
            }
        }

    for (auto& obj : _spatialObjs) { //спатіал і його функц - записати актуальні положеня об'єктів у сітку
            if (obj.logic && obj.baseObj->IsActive() && !obj.baseObj->IsDestroyed()) {
                obj.logic->Update(deltaTime);
            }
        }
}

void GameWorld::Destroy() {
    if (!_needsCleanup) {
        return;
    }

    std::erase_if(_physicsLinks, [this](const PhysicsLink& link) {
        if (!link.obj->IsDestroyed()) {
            return false;
        }
        _phys.DestroyBody(link.body);
        return true;
    });

    std::erase_if(_updatedObjects, [](IUpdatable* obj) {
        return dynamic_cast<IGameObject*>(obj)->IsDestroyed();
    });
    std::erase_if(_renderObjects, [](IDrawable* obj ) {
        return dynamic_cast<IGameObject*>(obj)->IsDestroyed();
    });

    std::erase_if(_spatialObjs, [](const SpatialObj& obj) {
     return obj.baseObj->IsDestroyed();
    });

   for (auto &snd: _grip | std::views::values) {
       std::erase_if(snd, [](const IGameObject* obj) { //фьорст - ключ, коорді. секонд - вектор
           return obj->IsDestroyed();
       });
   }

    std::erase_if(_gameObjectsALL, [](const std::unique_ptr<IGameObject>& obj) {
        return obj->IsDestroyed();
    });

    _needsCleanup = false;
}

void GameWorld::SetTarget(Target *target_) {
    _target = target_;
}

void GameWorld::ApplyChanges() {
    for (auto& obj : _pendingObjects) {
        if (obj->IsDestroyed()) {
            continue;
        }
        if (auto* phys = dynamic_cast<IPhysical*>(obj.get())) {
            auto* body = _phys.CreateBody(phys->GetPhysicsConfig());

            if (!body) {
                continue;
            }

            _physicsLinks.push_back({obj.get(), phys, body});
        }

        auto upd = dynamic_cast<IUpdatable*>(obj.get());
        auto draw = dynamic_cast<IDrawable*>(obj.get());

        if (draw) { //якщо є властивість драваблє, йде в сітку
            auto a = draw->GetBounds();

            int x = static_cast<int>(std::floor(a.min.x/CELL_SIZE));
            int y = static_cast<int>(std::floor(a.min.y/CELL_SIZE));
            int z = static_cast<int>(std::floor(a.min.z/CELL_SIZE));

            int X = static_cast<int>(std::floor(a.max.x/CELL_SIZE));
            int Y = static_cast<int>(std::floor(a.max.y/CELL_SIZE));
            int Z = static_cast<int>(std::floor(a.max.z/CELL_SIZE));

            for (int minX = x; minX <= X; minX++) {
                for (int minY = y; minY <= Y; minY++) {
                    for (int minZ = z; minZ <= Z; minZ++) {
                        _grip[{minX, minY, minZ}].push_back(obj.get());
                    }
                }
            }

            _spatialObjs.push_back({upd, draw, obj.get(), {x, y, z}, {X, Y, Z}}); //запонили поля СпатіалОбє в порядку їх обнов
            //апд - логік, драв - боді, обж.гет - бейзобж, х у з - мінСЕлл, Х У З - макс сел
            _renderObjects.push_back(draw);
        }
        else if (upd){ //сюди шось типу спавнера і тд
            _updatedObjects.push_back(upd);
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


std::vector<IDrawable *> GameWorld::GetRenderables(const Camera3D &camerd, float viewDist) {
    Vector3 cameraPOs = camerd.position; //позіція камєрі
    BoundingBox camBox{};

    camBox.min = {cameraPOs.x - viewDist, cameraPOs.y - viewDist, cameraPOs.z - viewDist};
    camBox.max = {cameraPOs.x + viewDist, cameraPOs.y + viewDist, cameraPOs.z + viewDist}; //так називаєма коробка видимості вокруг камєри

    int x = static_cast<int>(std::floor(camBox.min.x/CELL_SIZE));
    int y = static_cast<int>(std::floor(camBox.min.y/CELL_SIZE));
    int z = static_cast<int>(std::floor(camBox.min.z/CELL_SIZE));

    int X = static_cast<int>(std::floor(camBox.max.x/CELL_SIZE));
    int Y = static_cast<int>(std::floor(camBox.max.y/CELL_SIZE));
    int Z = static_cast<int>(std::floor(camBox.max.z/CELL_SIZE));

    std::pmr::unordered_set<IGameObject*> objects;

    for (int minX = x; minX <= X; minX++) {
        for (int minY = y; minY <= Y; minY++) {
            for (int minZ = z; minZ <= Z; minZ++) {
                Key k = {minX, minY, minZ};
                auto it = _grip.find(k); //не створюєм пусту ячєйку, просто шукаєм
                if (it != _grip.end()) {
                    for (auto& objPTR : it->second) {
                        objects.insert(objPTR);
                    }
                }
            }
        }
    }

    std::vector<IDrawable *> result;
    for (auto a : objects) {
        if (auto draw = dynamic_cast<IDrawable*>(a)) {
            result.push_back(draw);
        }
    }
    return result;
}

void GameWorld::SyncSpatialGrid() {
    for (auto& obj : _spatialObjs) {
        auto bounds = obj.body->GetBounds();

        Key newMin{
            static_cast<int>(std::floor(bounds.min.x / CELL_SIZE)),
           static_cast<int>(std::floor(bounds.min.y / CELL_SIZE)),
           static_cast<int>(std::floor(bounds.min.z / CELL_SIZE))
        };

        Key newMax{
            static_cast<int>(std::floor(bounds.max.x / CELL_SIZE)),
            static_cast<int>(std::floor(bounds.max.y / CELL_SIZE)),
            static_cast<int>(std::floor(bounds.max.z / CELL_SIZE))
        };

        if (obj.minCell == newMin && obj.maxCell == newMax) { //для випадків коли об'єкт займає прєжні ячєйкі - скачем др наступного
            continue;
        }

        for (int x = obj.minCell.x; x <= obj.maxCell.x; x++) {
            for (int y = obj.minCell.y; y <= obj.maxCell.y; y++) {
                for (int z = obj.minCell.z; z <= obj.maxCell.z; z++) {
                    auto it = _grip.find({x, y, z});

                    if (it != _grip.end()) {
                        std::erase(it->second, obj.baseObj); //видаляємо обж зі старих ячєєк
                    }
                }
            }
        }

        for (int x = newMin.x; x <= newMax.x; x++) {
            for (int y = newMin.y; y <= newMax.y; y++) {
                for (int z = newMin.z; z <= newMax.z; z++) {
                    _grip[{x,y,z}].push_back(obj.baseObj);
                }
            }
        }
        obj.minCell = newMin;
        obj.maxCell = newMax;
    }
}

void GameWorld::SyncPhysics() {
    for (const auto& link : _physicsLinks) {
        link.phys->SetPhysicsPosition(link.body->position, link.body->orientation);
    }
}

void GameWorld::DrawDebugGrid() const {
    if (_needGridDraw) { //NOLINT
        for (const auto& [key, objects] : _grip) {
            if (objects.empty()) {
                continue;
            }

            Vector3 center{
                (key.x + 0.5f) * CELL_SIZE, //NOLINT
                (key.y + 0.5f) * CELL_SIZE, //NOLINT
                (key.z + 0.5f) * CELL_SIZE //NOLINT
            };

            DrawCubeWires(center, CELL_SIZE, CELL_SIZE, CELL_SIZE, GREEN);
        }
    }
    else {
        return;
    }
}

void GameWorld::SetActiveObj(const std::vector<IDrawable *> &visible) {

    std::unordered_set visibleObjs(visible.begin(), visible.end());

    for (auto& obj : _spatialObjs) { //перевіряє якщо видимий - вмикнути. невидимий - вимкн
        obj.baseObj->SetActive(visibleObjs.contains(obj.body));
    }
}



