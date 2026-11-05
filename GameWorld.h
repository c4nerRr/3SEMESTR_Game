//
// Created by c4ner on 10/4/2026.
//

#ifndef INC_1_SEMESTR_GAMEWORLD_H
#define INC_1_SEMESTR_GAMEWORLD_H
#include <memory>
#include <vector>

#include "IDrawable.h"
#include "IGameObject.h"
#include "IUpdatable.h"
#include "Target.h"
#include <unordered_map>

#include "IPhysical.h"
#include "PhysicsWorld.h"


class GameWorld {

    bool _needGridDraw = false;
    const float CELL_SIZE = 20.0f;

    PhysicsWorld& _phys;

    std::vector<IDrawable*> _renderObjects; //observed, сирі показники
    std::vector<IUpdatable*> _updatedObjects;
    std::vector<std::unique_ptr<IGameObject>> _gameObjectsALL;
    std::vector<std::unique_ptr<IGameObject>> _pendingObjects;

    struct Key {
        int x{};
        int y{};
        int z{};

        //як порівн клбчі
        bool operator==(const Key &other) const {
            return x == other.x && y == other.y && z == other.z;
        }
    };
    //хеш з трох чисел йопта
    struct KeyHash {
        std::size_t operator()(const Key &k) const { //генер чисел через мапу
            return std::hash<int>()(k.x) ^ (std::hash<int>()(k.y) << 1) ^ (std::hash<int>()(k.z) << 2);
        }
    };

    std::unordered_map<Key, std::vector<IGameObject*>, KeyHash> _grip;

    struct SpatialObj { //щою не бігати постійно і не питати у ворога шо він може
        IUpdatable* logic{}; //можливість ходити
        IDrawable* body{}; //кості
        IGameObject* baseObj{}; //щоб покласти в потрібний _гріп

        Key minCell{}; //від мін селл до макс лежать ячєйкі які ВЖЕ записані.
        Key maxCell{};
        //напр. по осі Х об'єкт займає пространство від 19 до 21, розмір - 20. значить затрагує 0 і 1
    };
    std::vector<SpatialObj> _spatialObjs;

    bool _needsCleanup = false;

    struct PhysicsLink {
        IGameObject* obj{}; //чий це фіз обжект
        IPhysical* phys{}; //через кого передати розрах позицію
        PhysicsWorld::PhyscBody* body{}; //звідки взяти позицію розраховану
    };
    std::vector<PhysicsLink> _physicsLinks;


public:
    explicit GameWorld(PhysicsWorld& physicsWorld);
    ~GameWorld();

    void AddObject(std::unique_ptr<IGameObject> obj);

    void Update(float deltaTime);
    //void Draw() const;
    void Destroy();

    void SetTarget(Target* target_);
    void ApplyChanges();

    Target* _target = nullptr;

    struct HitResult {
        RayCollision collision;
        IGameObject* gameObject;
    };
    [[nodiscard]] HitResult GetClosestCollision(const Ray &ray);
     [[nodiscard]] const std::vector<std::unique_ptr<IGameObject>>& GetAllObjects() const;
    [[nodiscard]] const std::vector<IDrawable*>& GetRenderables() const;

    void DestroyObjects(IGameObject* obj);

   std::vector<IDrawable*> GetRenderables(const Camera3D& camerd, float viewDist);

    void SyncSpatialGrid();
    void SyncPhysics();

    void DrawDebugGrid() const;
    void SetActiveObj(const std::vector<IDrawable*>& visible);
};


#endif //INC_1_SEMESTR_GAMEWORLD_H