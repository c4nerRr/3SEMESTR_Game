//
// Created by c4ner on 10/30/2026.
//

#ifndef INC_1_SEMESTR_PHYSICSWORLD_H
#define INC_1_SEMESTR_PHYSICSWORLD_H
#include <format>
#include <memory>
#include <set>
#include <unordered_map>
#include <vector>

#include "DynamicBVH.h"
#include "raylib.h"
#include "raymath.h"


class PhysicsWorld {
    struct Face {
        Vector3 normal;
        std::vector<int> vertexIndices;
    };

    std::vector<Vector3> _scratchPoly;
    std::vector<Vector3> _scratchfPoky;


    public:
    using BodyId = std::uint64_t;

    enum class CollisionEventType {
        Begin,
        End
    };

    struct CollisionEvent {
        CollisionEventType type;
        BodyId first;
        BodyId second;
    };

    struct PhysicsObject { //NOLINT
        enum class Type {kryg, box, convex, capsulate, compound}; //форма
        Type type = Type::kryg;

        Vector3 position{}; //де створити тіло

        Quaternion orientation = QuaternionIdentity(); //початкова орієнтація

        float radius = 0.5f; //для сфери
        Vector3 halfSize{0.5f,0.5f,0.5f}; //для коробки

        std::vector<Vector3> vertices;
        std::vector<Vector3> normals;

        float mass = 1.0f; //масса
        float resition = 0.0f; //коеф упругості

        float friction = 0.5f; //трєніє

        std::vector<Face> faces;

        float height = 1.0f;
        std::vector<PhysicsObject> subShapes;
    };

    struct PhyscBody {
        PhysicsObject config; //копія налаштувань

        BodyId id = 0;

        Vector3 position{}; //тєкуща позіция
        Vector3 velocity{}; //швидкість по трьом осям
        Vector3 force{}; //сумма сил, прикладених перед очередним шагом
        float invertMass{}; //інертна масса тіпа лол

        //вращєніе
        Quaternion orientation = QuaternionIdentity();
        Vector3 angularVelocity{}; //омега(рад/с)
        Vector3 torque{}; //сума крутящіхся моментов

        Matrix invInertiaTensorBody{}; //I_body^-1 (константа)
        Matrix invInertiaTensorWorld{}; //I_world^-1 = R * I_body^-1 * R^T (перерах)
    };

    struct DynamicEntry {
        int leaf; //індекс листа в динам. дереві
        PhyscBody* body; //настояще фіз. тіло
    };
    DynamicBVH _dynamicBVH; //зберігається мєжду шагами фізики
    std::unordered_map<BodyId, DynamicEntry> _dynEntries; //дозволить найти лист або тіло по айді
    std::vector<std::pair<BodyId, BodyId>> _dynamicPairs;
    bool _useDynamicBVH = false;
    void BroadPhaseStatic(); //минула реалізація з перестройкой
    void BroadPhaseDynamic(); //обнова постійного дерева
    private:

    static constexpr float kFixedDt = 1.0f / 120.0f; //фіксований крок фізики
    static constexpr int kMaxSubSteps = 8;           //захист від "спіралі смерті"
    static constexpr int kSolverIterations = 12;

    Vector3 gravity{0.0f, -9.81f, 0.0f};  // если единица мира — метр
    float _accumulator = 0.0f;

    using ContactKey = std::pair<BodyId, BodyId>;

    BodyId _nextBodyId = 1;

    std::set<ContactKey> _previousContacts;
    std::set<ContactKey> _currentContacts;
    std::vector<CollisionEvent> _collisionEvents;

    void RegisterContact(const PhyscBody& a, const PhyscBody& b);
    void FinishContactEvents();

    std::vector<std::unique_ptr<PhyscBody>> _body;
    [[nodiscard]]BoundingBox GetBodyBounds(const PhyscBody& body) const;

    struct BvhNode {
        BoundingBox bounds{};
        PhyscBody* body{}; //у листа адреса одного тіла
        int left{-1}, right{-1}; //індекси двух діт. коробка + коло
    };

    struct BodyPair {
        PhyscBody* first;
        PhyscBody* second;
    };

    std::vector<BvhNode> _nodes; //усі вузли дерева
    std::vector<BodyPair> _candidates; //можливу стички для цього кроку

    int BuildNode(std::vector<PhyscBody*>& bod, int begin, int end, int depth);
    void FindPairs(int a, int b);
    void BroadPhase();

    struct Contact {
        PhyscBody* a{};
        PhyscBody* b{};
        Vector3 point{};   //точка контакту (світові коорд)
        Vector3 normal{};  //нормаль від a до b
        float depth{};     //глибина проникнення

        //рахується в PrepareContacts
        Vector3 rA{}, rB{};
        Vector3 t1{}, t2{};
        float massN{}, massT1{}, massT2{};
        float bias{};

        //накопичені імпульси (для clamp)
        float jn{}, jt1{}, jt2{};
    };
    std::vector<Contact> _contacts;


    void ApplyContactImpulse(PhyscBody &a, PhyscBody &b, Vector3 contactPoint, Vector3 normal, float depth);

    void ResolveSpherePair(const BodyPair& pair);
    void ResolveBoxPair(const BodyPair& pair);
    void ResolveConvexPair(const BodyPair& pair);
    void ResolveBoxSphere(const BodyPair& pair); //narrow phase
    void ResolveCompoundPair(const BodyPair& pair);


    void PrepareContacts(float dt);
    void SolveContacts();

    void StepFixed(float dt);

    static BoundingBox MergeBounds(const BoundingBox& b1, const BoundingBox& b2);


    public:
    PhysicsWorld();
    ~PhysicsWorld();

    //-------------------------
    static Matrix CalculBoxInertia(float mass, Vector3 halfSize);
    static Matrix CalcSphereInertia(float mass, float radius);

    PhyscBody* CreateBody(const PhysicsObject& objectr);
    void DestroyBody(PhyscBody* body);
    void ApplyForce(PhyscBody* body, const Vector3& force); //прімініть сілу
    void ApplyImpulse(PhyscBody* body, const Vector3& impulse);

    void Step(float dt);
    std::vector<CollisionEvent> ConsumeCollisionEvents();

    struct RayHit {
        PhyscBody* body{};
        RayCollision collision{};
    };
    [[nodiscard]] RayHit Raycast(Ray ray) const;

    struct BroadPhaseStats {
        std::uint64_t samples = 0; //число ізмєряних шагов
        double totalMs = 0.0; //сумарний час широкої фази в мілісек
        double totalPairs = 0.0; //сумарна колькість потенціальних пар
        [[nodiscard]] double AverageMs() const;
        [[nodiscard]] double AveragePairs() const;
    };
    private:
    BroadPhaseStats _broadStats; //тіпа накоплєніе ізменєнія тєкущего рєжима...
    int _broadWarmup = 120; //перші 120 викликів для статистики
    public:
    void SetDynamicBroadPhase(bool enabled);
    bool UsesDynamicBroadPhase() const;
    const BroadPhaseStats& GetBroadPhaseStats() const;
    void UpdateBroadPhaseForBenchmark();
};


#endif //INC_1_SEMESTR_PHYSICSWORLD_H