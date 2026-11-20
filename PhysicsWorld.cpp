//
// Created by c4ner on 10/30/2026.
//

#include "PhysicsWorld.h"

#include <algorithm>
#include <complex>
#include <cfloat>
#include <chrono>

#include "raymath.h"

namespace {
    constexpr float kSlop = 0.005f; //допустиме проникнення
    constexpr float kBaumarte = 0.2f; //яку частку проникнення гасимо за крок
    constexpr float kMaxPushSpeed = 2.0f; //ліміт швидкості виштовхування
    constexpr float kBounceThreshold = 1.0f; //нижче цієї швидкості відскоку нема
    constexpr float kLinearDamping = 0.05f;  //1/с
    constexpr float kAngularDamping = 0.6f;  //1/с - гасить "космос"

    using Body = PhysicsWorld::PhyscBody;

    inline Vector3 Add(Vector3 a, Vector3 b) {
        return Vector3Add(a,b);
    }
    inline Vector3 Sub(Vector3 a, Vector3 b) {
        return Vector3Subtract(a, b);
    }
    inline Vector3 Mul(Vector3 a, float s) {
        return Vector3Scale(a, s);
    }
    inline Vector3 Neg(Vector3 a) {
        return Vector3Negate(a);
    }
    inline float Dot(Vector3 a, Vector3 b) {
        return Vector3DotProduct(a, b);
    }
    inline Vector3 Cross(Vector3 a, Vector3 b) {
        return Vector3CrossProduct(a, b);
    }
    inline float Len(Vector3 a) {
        return Vector3Length(a);
    }

    struct Obb { //прікольчік тіпа коробка: центр, 3 осі одиничні і 3 піврозміри
        Vector3 c;
        Vector3 u[3];
        float e[3];
    };

    Obb MakeObb(const Body& b) {
        Obb o{};
        o.c = b.position;
        o.u[0] = Vector3RotateByQuaternion({1.0f, 0.0f, 0.0f}, b.orientation);
        o.u[1] = Vector3RotateByQuaternion({0.0f, 1.0f, 0.0f}, b.orientation);
        o.u[2] = Vector3RotateByQuaternion({0.0f, 0.0f, 1.0f}, b.orientation);
        o.e[0] = b.config.halfSize.x;
        o.e[1] = b.config.halfSize.y;
        o.e[2] = b.config.halfSize.z;
        return o;
    };

    //S Hodgman:ишаємо точки з dot(p, n) <= d
    std::vector<Vector3> ClipPolygon(const std::vector<Vector3>& in, Vector3 n, float d) { //TODO: тут нада пояснение
        std::vector<Vector3> out;
        out.reserve(in.size() + 2);
        const size_t cnt = in.size();
        for (size_t i = 0; i < cnt; ++i) {
            const Vector3 cur = in[i];
            const Vector3 nxt = in[(i + 1) % cnt];
            const float dc = Dot(n, cur) - d;
            const float dn = Dot(n, nxt) - d;
            const bool curIn = dc <= 0.0f;
            const bool nxtIn = dn <= 0.0f;
            if (curIn) {
                out.push_back(cur);
            }
            if (curIn != nxtIn) {
                const float t = dc / (dc - dn);
                out.push_back(Add(cur, Mul(Sub(nxt, cur), t)));
            }
        }
        return out;
    }

    Vector3 PointVelocity(const Body& b, Vector3 r) { //TODO: тут тож надо пояснение
        return Add(b.velocity, Cross(b.angularVelocity, r));
    }

    //імпульс P прикладений у точці з плечем r
    void ApplyImpulseAt(Body& b, Vector3 r, Vector3 p) {
        if (b.invertMass == 0.0f) {
            return;
        }
        b.velocity = Add(b.velocity, Mul(p, b.invertMass));
        b.angularVelocity = Add(b.angularVelocity, Vector3Transform(Cross(r,p), b.invInertiaTensorWorld));
    }

    float EffectiveMas(const Body& a, const Body& b, Vector3 rA, Vector3 rB, Vector3 dir) {
        const Vector3 ra = Cross(rA, dir);
        const Vector3 rb = Cross(rB, dir);
        const float k = a.invertMass + b.invertMass + Dot(ra, Vector3Transform(ra, a.invInertiaTensorWorld)) + Dot(rb, Vector3Transform(rb, b.invInertiaTensorWorld));
        return k > 0.0f ? 1.0f / k : 0.0f;
    }

    Vector3 GetSupport (const Body& body, Vector3 dir) {
        if (body.config.vertices.empty()) {
            return body.position;
        }
        float maxDot = -FLT_MAX;
        Vector3 bestVertex = body.position;

        for (const auto& i : body.config.vertices) {
            Vector3 v = Vector3RotateByQuaternion(i, body.orientation);
            Vector3 worldPos = Add(body.position, v);

            //скалярний добуток. показує, наскільки сильно точка "стирчить" у напрямку dir
            float currentDot = Dot(worldPos, dir);

            if (currentDot > maxDot) {
                maxDot = currentDot;
                bestVertex = worldPos;
            }
        }
        return bestVertex;
    }
}


//----------------------------------------------------------------------------


void PhysicsWorld::RegisterContact(const PhyscBody &a, const PhyscBody &b) {
    const BodyId first = std::min(a.id, b.id);
    const BodyId second = std::max(a.id, b.id);

    _currentContacts.emplace(first, second);
}

void PhysicsWorld::FinishContactEvents() {
    for (const auto& pair : _currentContacts) {
        if (!_previousContacts.contains(pair)) {
            _collisionEvents.push_back({CollisionEventType::Begin,pair.first,pair.second});
        }
    }

    for (const auto& pair : _previousContacts) {
        if (!_currentContacts.contains(pair)) {
            _collisionEvents.push_back({CollisionEventType::End,pair.first,pair.second});
        }
    }

    _previousContacts.swap(_currentContacts);
    _currentContacts.clear();
}

//-----------------------------це вже тут у мене BVH (broad phase)

BoundingBox PhysicsWorld::GetBodyBounds(const PhyscBody &body) const { //для дерева NOLINT
    Vector3 extent {}; //для коробки це відставнь від центру до граней по х у з

    if (body.config.type == PhysicsObject::Type::kryg) {
        const float radius = body.config.radius;

        extent = {radius, radius, radius};
    }
    else if (body.config.type == PhysicsObject::Type::box) {
        //AABB повернутої коробки  extent_k = sum_i |u_i[k]| * e_i
        const Obb obb = MakeObb(body);
        for (int i = 0; i < 3; i++) {
            extent.x += std::abs(obb.u[i].x) * obb.e[i];
            extent.y += std::abs(obb.u[i].y) * obb.e[i];
            extent.z += std::abs(obb.u[i].z) * obb.e[i];
        }
    }
    else if (body.config.type == PhysicsObject::Type::convex) {

        if (body.config.vertices.empty() ) {
            return {body.position, body.position};
        }

        Vector3 minP = { FLT_MAX, FLT_MAX, FLT_MAX};
        Vector3 maxP = { -FLT_MAX, -FLT_MAX, -FLT_MAX};
        for (auto& i : body.config.vertices) {
            auto v = Vector3RotateByQuaternion(i, body.orientation);
           Vector3 worldPos = Add(body.position, v);

            minP = Vector3Min(minP, worldPos);
            maxP = Vector3Max(maxP, worldPos);
        }
        return {minP, maxP};
    }
    else if (body.config.type == PhysicsObject::Type::compound) {
        float boundRadius = 0.0f;

        for (const auto& part : body.config.subShapes) {
            const float reach = Vector3Length(part.position) + part.height * 0.5f+ part.radius;
            boundRadius = std::max(boundRadius, reach);
        }
        extent = {boundRadius, boundRadius, boundRadius};
    }
    const Vector3 min = Vector3Subtract(body.position, extent);
    const Vector3 max = Vector3Add(body.position, extent);

    return {min, max};
}

int PhysicsWorld::BuildNode(std::vector<PhyscBody *> &bod, int begin, int end, int depth) {
    BvhNode node{};

    if (end - begin == 1) {
        node.body = bod[begin]; //в групі залишилось одне тіло і тоді це лист
        node.bounds = GetBodyBounds(*node.body);
    }
    else {
        const int midle = begin + (end - begin) / 2; //ділимо группу на 2 +- рівні часті
        const int axis = depth % 3; //хз шо ділим по х

        auto coord = [axis](const PhyscBody* body) {
          const auto& p = body->position;
            if (axis == 0) {
                return p.x;
            }
            if (axis == 1) {
                return p.y;
            }
            return p.z;
        };
        std::ranges::nth_element(bod.begin() + begin, bod.begin() + midle, bod.begin() + end, [&](const auto* a, const auto& b) {
            return coord(a) < coord(b); //розкладаємо ворогів по сторонам чисто
        });

        node.left = BuildNode(bod, begin, midle, depth + 1);
        node.right = BuildNode(bod, midle, end, depth + 1); //кожна половина тим же чином дивиться на своє піддерево

        node.bounds = MergeBounds(_nodes[node.left].bounds, _nodes[node.right].bounds); //границі батьків охоплюють 2 дітей, ну тобто листи тіпа
    }
    _nodes.push_back(node);
    return static_cast<int>(_nodes.size()) - 1; //індекс вузла який щойно побудували
}

void PhysicsWorld::FindPairs(int a, int b) {
    const auto& A = _nodes[a];
    const auto& B = _nodes[b];

    if (a == b) {
        if (A.body) {
            return;
        }
        FindPairs(A.left, A.left); //шукаєм пари всередині лівої половини
        FindPairs(A.left, B.right); //між половинами
        FindPairs(A.right, A.right); //всередині правої половини
        return;
    }
    if (!CheckCollisionBoxes(A.bounds, B.bounds)) { //якшо коробки цих двух узлов розійшлись то відсікаємо цілу вітку
        return;
    }
    if (A.body && B.body) {
        _candidates.push_back({A.body, B.body}); //два різних тіла, їх коробки пересіклись
    }
    else if (!A.body) {
        FindPairs(A.left, b);
        FindPairs(A.right, b); //А - вітка. тому просто чекаєм кожного дитя проти В
    }
    else {
        FindPairs(a, B.left);
        FindPairs(a, B.right); //А - лист, тому гуляєм по В
    }
}

void PhysicsWorld::BroadPhaseStatic() { //фізічєскій шаг
    _candidates.clear();
    _nodes.clear();

    if (_body.empty()) {
        return; //пустий мір тому нашо дерево
    }

    std::vector<PhyscBody*> bods;
    bods.reserve(_body.size()); //TODO: а не краще резерв зробити?
    for (const auto& bod : _body) {
        bods.push_back(bod.get());
    }
    BuildNode(bods, 0, static_cast<int>(bods.size()), 0);

    const int root = static_cast<int>(_nodes.size()) - 1; //корінь - останній
    FindPairs(root, root); //шукаємо ВСІ ПАРИ в мірє , починаючи з корня
}

void PhysicsWorld::BroadPhaseDynamic() {
    _candidates.clear();
    for (const auto& body : _body) {
        const BoundingBox bounds = GetBodyBounds(*body);
          auto it = _dynEntries.find(body->id);
        if (it == _dynEntries.end()) {
            const int leaf = _dynamicBVH.Insert(body->id, bounds);
            _dynEntries.emplace( body->id, DynamicEntry{leaf, body.get()}
            );
        }
        else {
            _dynamicBVH.Update(it->second.leaf, bounds);
        }
    }
    _dynamicBVH.GetPairs(_dynamicPairs);
    for (const auto& pair : _dynamicPairs) {
        _candidates.push_back({_dynEntries.at(pair.first).body,_dynEntries.at(pair.second).body});
    }
}

void PhysicsWorld::BroadPhase() {
    const auto start = std::chrono::steady_clock::now();
    if (_useDynamicBVH) {
        BroadPhaseDynamic();
    }
    else {
        BroadPhaseStatic();
    }
    const double elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();

    if (_broadWarmup > 0) {
        --_broadWarmup;
        return;
    }

    ++_broadStats.samples;
    _broadStats.totalMs += elapsed;
    _broadStats.totalPairs += static_cast<double>(_candidates.size());
}


BoundingBox PhysicsWorld::MergeBounds(const BoundingBox &b1, const BoundingBox &b2) {
    return {Vector3Min(b1.min, b2.min), Vector3Max(b1.max, b2.max)}; //одна коробка, яка цілком накриває дві ісходні
}


//----------------------------
//ура наровінг фаз, вонпа тут тільки створює контакти


void PhysicsWorld::ApplyContactImpulse(PhyscBody &a, PhyscBody &b, Vector3 contactPoint, Vector3 normal, float depth) {
   Contact c;
    c.a = &a;
    c.b = &b;
    c.point = contactPoint;
    c.normal = normal;
    c.depth = depth;
    _contacts.push_back(c);
    RegisterContact(a,b);
}

void PhysicsWorld::ResolveCompoundPair(const BodyPair &pair) { //TODO: карточний домік а не функція. постижусь і перепишу колись навєрно
        using Type = PhysicsObject::Type;

        auto makeShapes = [](const PhyscBody& body) {
            std::vector<PhyscBody> shapes;

            if (body.config.type != Type::compound) {
                shapes.push_back(body);
                return shapes;
            }
            constexpr int samples = 5;
            shapes.reserve(body.config.subShapes.size() * samples);
            for (const auto& part : body.config.subShapes) {
                if (part.type != Type::capsulate)
                    continue;
                for (int i = 0; i < samples; ++i) {
                    const float t = static_cast<float>(i) / (samples - 1);

                    Vector3 local{0.0f,-part.height * 0.5f + part.height * t,0.0f};

                    local = Vector3Add(part.position,Vector3RotateByQuaternion(local, part.orientation));

                    PhyscBody sphere{};

                    sphere.id = body.id;
                    sphere.config.type = Type::kryg;
                    sphere.config.radius = part.radius;

                    sphere.position = Vector3Add(
                        body.position,
                        Vector3RotateByQuaternion(local, body.orientation)
                    );
                    shapes.push_back(sphere);
                }
            }
            return shapes;
        };
    auto shapesA = makeShapes(*pair.first);
    auto shapesB = makeShapes(*pair.second);

    for (auto& a : shapesA) {
        for (auto& b : shapesB) {
            const size_t firstContact = _contacts.size();

            if (a.config.type == Type::kryg &&
                b.config.type == Type::kryg) {
                ResolveSpherePair({&a, &b});
                }
            else if (
                (a.config.type == Type::kryg &&
                 b.config.type == Type::box) ||
                (a.config.type == Type::box &&
                 b.config.type == Type::kryg)
            ) {
                ResolveBoxSphere({&a, &b});
            }

            for (size_t i = firstContact; i < _contacts.size(); ++i) {
                auto& contact = _contacts[i];

                contact.a = contact.a == &a
                    ? pair.first : pair.second;

                contact.b = contact.b == &a
                    ? pair.first : pair.second;
            }
        }
    }
}

void PhysicsWorld::ResolveSpherePair(const BodyPair &pair) {
    auto& a = *pair.first;
    auto& b = *pair.second;

    const Vector3 delta = Vector3Subtract(b.position, a.position);
    const float dist = Vector3Length(delta);
    const float rSum = a.config.radius + b.config.radius;

    if (dist >= rSum) {
        return;
    }
    const Vector3 n = dist > 1e-5 ? Mul(delta, 1.0f / dist) : Vector3{0.0f, 1.0f, 0.0f};
    float depth = rSum - dist;

    const Vector3 p = Add(a.position,  Mul(n, a.config.radius - depth * 0.5f));

    ApplyContactImpulse(a, b, p, n, depth);
}

void PhysicsWorld::ResolveBoxPair(const BodyPair &pair) {
    auto& a = *pair.first;
    auto& b = *pair.second;

    const Obb A = MakeObb(a);
    const Obb B = MakeObb(b);
    const Vector3 t = Sub(B.c, A.c);

    float bestPen = FLT_MAX;
    int bestAxis = -1;
    Vector3 bestN{};

    //SAT: поверне тут фалсе якшо шось роздуліє коробки
    auto testAxis = [&](Vector3 L, int idx) -> bool {
        const float len = Len(L);
        if (len < 1e-4f) {
            return true; //паралельні ребра: вісь вироджена, ігнор
        }
        L = Mul(L, 1.0f / len);

        float ra = 0.0f;
        float rb = 0.0f;
        for (int i = 0; i < 3; ++i) {
            ra += A.e[i] * std::abs(Dot(L, A.u[i]));
            rb += B.e[i] * std::abs(Dot(L, B.u[i]));
        }
        const float dist = Dot(t, L);
        const float pen = ra + rb - std::abs(dist);

        if (pen < 0.0f) {
            return false;
        }

        const bool isEdge = idx >= 6;
        // ребра мають суттєво "виграти" у граней, інакше будуть блимати грань<->ребро
        if (isEdge ? (pen * 1.05f + 0.001f < bestPen) : (pen < bestPen)) {
            bestPen = pen;
            bestAxis = idx;
            bestN = dist < 0.0f ? Neg(L) : L; //завжди від A до B
        }
        return true;
    };

    for (int i = 0; i < 3; i++) {
        if (!testAxis(A.u[i], i)) {
            return;
        }
    }
    for (int i = 0; i < 3; i++) {
        if (!testAxis(B.u[i], 3+i)) {
            return;
        }
    }
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (!testAxis(Cross(A.u[i], B.u[j]), 6 + 3 * i + j)) {
                return;
            }
        }
    }
    if (bestAxis < 0) {
        return;
    }

    //---------------------
    //грань і ще одна грань. кліпінг
    if (bestAxis < 6) {
        const bool refIsA = bestAxis < 3;
        const Obb& R = refIsA ? A : B; //референсна коробка
        const Obb& I = refIsA ? B : A; //інцидентна
        const int ri = bestAxis % 3;
        const Vector3 refN = refIsA ? bestN : Neg(bestN); //назовні з референсної

        // інцидентна грань - найбільш протилежна refN
        int ii = 0;
        float maxD = 0.0f;
        for (int j = 0; j < 3; ++j) {
            const float d = Dot(I.u[j], refN);
            if (std::abs(d) > std::abs(maxD)) {
                maxD = d;
                ii = j;
            }
        }
        const Vector3 incN = maxD > 0.0f ? Neg(I.u[ii]) : I.u[ii];
        const Vector3 fc = Add(I.c, Mul(incN, I.e[ii]));
        const int j1 = (ii + 1) % 3;
        const int j2 = (ii + 2) % 3;
        const Vector3 s1 = Mul(I.u[j1], I.e[j1]);
        const Vector3 s2 = Mul(I.u[j2], I.e[j2]);

        std::vector<Vector3> poly = {
            Add(Add(fc, s1), s2),
            Add(Sub(fc, s1), s2),
            Sub(Sub(fc, s1), s2),
            Sub(Add(fc, s1), s2)
        };

        //обріз по 4 бічних площинах референсної грані
        for (int k = 1; k <= 2; ++k) {
            const int ax = (ri + k) % 3;
            const float cd = Dot(R.u[ax], R.c);
            poly = ClipPolygon(poly, R.u[ax], cd + R.e[ax]);
            poly = ClipPolygon(poly, Neg(R.u[ax]), -cd + R.e[ax]);
        }

        //лишаю точки, що реально під референсною гранню
        const float refD = Dot(refN, R.c) + R.e[ri];
        for (const Vector3& p : poly) {
            const float sep = Dot(refN, p) - refD; // <0 - всередині
            if (sep <= 0.0f) {
                const Vector3 point = Sub(p, Mul(refN, sep * 0.5f));
                ApplyContactImpulse(a, b, point, bestN, -sep);
            }
        }
        return;
    }

    //----------------
    //ну тут ребро вс ребро...........
    const int e = bestAxis - 6;
    const int i = e / 3;
    const int j = e % 3;

    Vector3 pa = A.c;
    Vector3 pb = B.c;
    for (int k = 0; k < 3; ++k) {
        if (k != i) {
            pa = Add(pa, Mul(A.u[k], Dot(A.u[k], bestN) > 0.0f ? A.e[k] : -A.e[k]));
        }
        if (k != j) {
            pb = Add(pb, Mul(B.u[k], Dot(B.u[k], bestN) > 0.0f ? -B.e[k] : B.e[k]));
        }
    }

    // найближчі точки двох прямих
    const Vector3 d1 = A.u[i];
    const Vector3 d2 = B.u[j];
    const Vector3 r = Sub(pa, pb);
    const float bb = Dot(d1, d2);
    const float c = Dot(d1, r);
    const float f = Dot(d2, r);
    const float denom = 1.0f - bb * bb;
    const float s = denom > 1e-6f ? (bb * f - c) / denom : 0.0f;
    const float tt = bb * s + f;

    const Vector3 p1 = Add(pa, Mul(d1, s));
    const Vector3 p2 = Add(pb, Mul(d2, tt));
    const Vector3 point = Mul(Add(p1, p2), 0.5f);

    ApplyContactImpulse(a, b, point, bestN, bestPen);
}

void PhysicsWorld::ResolveConvexPair(const BodyPair &pair) {
    auto& a = *pair.first;
    auto& b = *pair.second;

    float bestPen = FLT_MAX; //мін значення проникнення
    Vector3 bestN{};

    auto testAxis = [&](Vector3 axis) {
        if (Len(axis)< 1e-4f) {
            return true;
        }
        axis = Mul(axis, 1.0f / Len(axis)); //нормалізація

        Vector3 pMaxA = GetSupport(a, axis);
        Vector3 pMinA = GetSupport(a, Neg(axis));
        Vector3 pMaxB = GetSupport(b, axis);
        Vector3 pMinB = GetSupport(b, Neg(axis));

        float maxA = Dot(pMaxA, axis);
        float minA = Dot(pMinA, axis);
        float maxB = Dot(pMaxB, axis);
        float minB = Dot(pMinB, axis);

        if (maxA < minB || maxB < minA) {
            return false; //нема зіткнення
        }

        float overlap1 = maxA - minB; //якшо нема дірки, значить вони вмялись. рахуємо глибину
        float overlap2 = maxB - minA;
        float pen = std::min(overlap1, overlap2);

        if (pen < bestPen) {
            bestPen = pen;
            Vector3 centerDir = Sub(a.position, b.position);
            bestN = (Dot(centerDir, axis) > 0.0f ? axis : Neg(axis));
        }
        return true;
    };
    for (const auto& n : a.config.normals) {
        Vector3 worldN = Vector3RotateByQuaternion(n, a.orientation);
        if (!testAxis(worldN)) {
            return;
        }
    }
    for (const auto& n : b.config.normals) {
        Vector3 worldN = Vector3RotateByQuaternion(n, b.orientation);
        if (!testAxis(worldN)) {
            return;
        }
    }
    if (bestPen == FLT_MAX) {
        return;
    }

    int bestFaceA = -1;
    int bestFaceB = -1;
    int count{};
    float maxDot = -FLT_MAX;
    for (const auto& n : a.config.faces) {
        Vector3 w = Vector3RotateByQuaternion(n.normal, a.orientation);
        auto y = Dot(w, bestN);

        if (y > maxDot) {
            maxDot = y;
            bestFaceA = count;
        }
        count++;
    }
    count = 0;
    float minDot = FLT_MAX;
    for (const auto& n : b.config.faces) {
        Vector3 w = Vector3RotateByQuaternion(n.normal, b.orientation);
        auto y = Dot(w, bestN);
        if (y < minDot) {
            minDot = y;
            bestFaceB = count;
        }
        count++;
    }
    _scratchfPoky.clear();
    _scratchPoly.clear();

    const auto& FACEBBLIAAA = b.config.faces[bestFaceB];
    for (auto u : FACEBBLIAAA.vertexIndices) {
        auto locVertex = b.config.vertices[u];
        auto rot = Vector3RotateByQuaternion(locVertex, b.orientation);
        auto pos = Add(b.position, rot);
        _scratchfPoky.push_back(pos);
    }

    const auto& FACEAAAA = a.config.faces[bestFaceA];
    for (auto u : FACEAAAA.vertexIndices) {
        auto locVertex = a.config.vertices[u];
        auto rot = Vector3RotateByQuaternion(locVertex, a.orientation);
        auto pos = Add(a.position, rot);
        _scratchPoly.push_back(pos);
    }

    for (size_t i = 0; i < _scratchfPoky.size(); ++i) {
        auto v1 = _scratchfPoky[i];
        auto v2 = _scratchfPoky[(i+1)%_scratchfPoky.size()];
        auto edge = Sub(v2, v1);

        auto wallNorm = Vector3Normalize(Cross(edge, bestN));
        auto d = Dot(wallNorm, v1);

        _scratchPoly = ClipPolygon(_scratchPoly, wallNorm, d);
    }

    auto refPoint = _scratchfPoky[0];
    auto refNormal = Vector3RotateByQuaternion(a.config.faces[bestFaceA].normal, a.orientation);

    for (const auto& n : _scratchPoly) {
        auto diff = Sub(n, refPoint);
        auto dist = Dot(diff, refNormal);

        if (dist <= 0.0001f) {
            auto depth = -dist;
            ApplyContactImpulse(a,b, n,bestN,depth); //n - де вдарился, бестН - ось виштовхування, депз - наскільки глибоко
        }
    }
}

void PhysicsWorld::ResolveBoxSphere(const BodyPair &pair) {
    PhyscBody* boxBody = pair.first;
    PhyscBody* sphereBody = pair.second;

    if (boxBody-> config.type == PhysicsObject::Type::kryg) {
        std::swap(boxBody, sphereBody);
    }

    if (boxBody->config.type != PhysicsObject::Type::box || sphereBody->config.type != PhysicsObject::Type::kryg) {
        return;
    }

    const Vector3 half = boxBody->config.halfSize;
    const float r = sphereBody->config.radius;

    //центр сфери в локальних координатах коробки
    const Vector3 local = Vector3RotateByQuaternion(
        Sub(sphereBody->position, boxBody->position), QuaternionInvert(boxBody->orientation));
    const Vector3 nearest = Vector3Clamp(local, Neg(half), half);
    const Vector3 diff = Sub(local, nearest);
    const float dist = Len(diff);

    if (dist > r) {
        return;
    }

    Vector3 localN;
    Vector3 localPoint;
    float depth;

    if (dist > 1e-5f) {
        localN = Mul(diff, 1.0f / dist);
        localPoint = nearest;
        depth = r - dist;
    }
    else {
        //центр сфери всередині коробки - виштовхую через найближчу грань
        const float px = half.x - std::abs(local.x);
        const float py = half.y - std::abs(local.y);
        const float pz = half.z - std::abs(local.z);
        localPoint = local;

        if (px <= py && px <= pz) {
            const float s = local.x >= 0.0f ? 1.0f : -1.0f;
            localN = {s, 0.0f, 0.0f};
            localPoint.x = s * half.x;
            depth = px + r;
        }
        else if (py <= pz) {
            const float s = local.y >= 0.0f ? 1.0f : -1.0f;
            localN = {0.0f, s, 0.0f};
            localPoint.y = s * half.y;
            depth = py + r;
        }
        else {
            const float s = local.z >= 0.0f ? 1.0f : -1.0f;
            localN = {0.0f, 0.0f, s};
            localPoint.z = s * half.z;
            depth = pz + r;
        }
    }

    const Vector3 n = Vector3RotateByQuaternion(localN, boxBody->orientation); //від коробки до сфери
    const Vector3 p = Add(boxBody->position, Vector3RotateByQuaternion(localPoint, boxBody->orientation));

    ApplyContactImpulse(*boxBody, *sphereBody, p, n, depth);
}



//------------------------------------------------------
//СОЛВЕР ТУТ!!!!  Solver (sequential impulses)


void PhysicsWorld::PrepareContacts(const float dt) {
    for (auto& c : _contacts) {
        const Body& a = *c.a;
        const Body& b = *c.b;

        c.rA = Sub(c.point, a.position);
        c.rB = Sub(c.point, b.position);
        c.jn = c.jt1 = c.jt2 = 0.0f;

        c.massN = EffectiveMas(a, b, c.rA, c.rB, c.normal);

        const Vector3 ref = std::abs(c.normal.x) > 0.57f ? Vector3{0.0f, 1.0f, 0.0f} : Vector3{1.0f, 0.0f, 0.0f};
        c.t1 = Vector3Normalize(Cross(c.normal, ref));
        c.t2 = Cross(c.normal, c.t1);
        c.massT1 = EffectiveMas(a, b, c.rA, c.rB, c.t1);
        c.massT2 = EffectiveMas(a, b, c.rA, c.rB, c.t2);

        //шв виштовхування з проникненням Baumgarte, але в швидкості, а не в позиції)
        const float pen = std::min(std::max(c.depth - kSlop, 0.0f) * kBaumarte / dt, kMaxPushSpeed);

        //відскок
        const float vn = Dot(Sub(PointVelocity(b, c.rB), PointVelocity(a, c.rA)), c.normal);
        const float rest = std::clamp(std::min(a.config.resition, b.config.resition), 0.0f, 1.0f);
        const float bounce = vn < -kBounceThreshold ? -rest * vn : 0.0f;

        c.bias = std::max(pen, bounce);
    }
}

void PhysicsWorld::SolveContacts() {
    for (int it = 0; it < kSolverIterations; ++it) {
        for (auto& c : _contacts) {
            Body& a = *c.a;
            Body& b = *c.b;

            // --- нормаль ---
            {
                const Vector3 vrel = Sub(PointVelocity(b, c.rB), PointVelocity(a, c.rA));
                const float vn = Dot(vrel, c.normal);

                float lambda = c.massN * (c.bias - vn);
                const float old = c.jn;
                c.jn = std::max(old + lambda, 0.0f); //притягувати не можна, тільки відштовхувати
                lambda = c.jn - old;

                const Vector3 P = Mul(c.normal, lambda);
                ApplyImpulseAt(a, c.rA, Neg(P));
                ApplyImpulseAt(b, c.rB, P);
            }

            // --- тертя (конус Кулона по двох дотичних) ---
            const float mu = std::sqrt(a.config.friction * b.config.friction);
            const float maxF = mu * c.jn;

            auto friction = [&](Vector3 tangent, float mass, float& acc) {
                const Vector3 vrel = Sub(PointVelocity(b, c.rB), PointVelocity(a, c.rA));
                float lambda = -mass * Dot(vrel, tangent);
                const float old = acc;
                acc = std::clamp(old + lambda, -maxF, maxF);
                lambda = acc - old;

                const Vector3 P = Mul(tangent, lambda);
                ApplyImpulseAt(a, c.rA, Neg(P));
                ApplyImpulseAt(b, c.rB, P);
            };
            friction(c.t1, c.massT1, c.jt1);
            friction(c.t2, c.massT2, c.jt2);
        }
    }
}

PhysicsWorld::PhysicsWorld() = default;

PhysicsWorld::~PhysicsWorld() = default;

Matrix PhysicsWorld::CalculBoxInertia(float mass, Vector3 halfSize) {
    if (mass <= 0.0f) {
        return Matrix(0);
    }
    float dx = 2.0f * halfSize.x;
    float dy = 2.0f * halfSize.y;
    float dz = 2.0f * halfSize.z;

    float Ixx = (1.0f / 12.0f) * mass * (dy * dy + dz * dz);
    float Iyy = (1.0f / 12.0f) * mass * (dx * dx + dz * dz);
    float Izz = (1.0f / 12.0f) * mass * (dx * dx + dy * dy);

    Matrix I = MatrixIdentity();
    I.m0 = 1.0f / Ixx;
    I.m5 = 1.0f / Iyy;
    I.m10 = 1.0f / Izz;

    return I;
}

Matrix PhysicsWorld::CalcSphereInertia(float mass, float radius) {
    if (mass <= 0.0f) {
        return Matrix(0);
    }
    float I = (2.0f / 5.0f) * mass * radius * radius;
    Matrix m = MatrixIdentity();
    m.m0 = 1.0f / I;
    m.m5 = 1.0f / I;
    m.m10 = 1.0f / I;
    return m;
}

PhysicsWorld::PhyscBody * PhysicsWorld::CreateBody(const PhysicsObject &objectr) {

    if (objectr.mass < 0.0f) {
        return nullptr;
    }

    if (objectr.type == PhysicsObject::Type::kryg && objectr.radius <= 0.0f) {
        return nullptr;
    }
    if (objectr.type == PhysicsObject::Type::box) {
        if (objectr.halfSize.x <= 0.0f ||objectr.halfSize.y <= 0.0f ||objectr.halfSize.z <= 0.0f)
        {
            return nullptr;
        }
    }

    auto c =  std::make_unique<PhyscBody>(objectr);
    c->id = _nextBodyId++;

    c->position = objectr.position;
    c->orientation = QuaternionNormalize(objectr.orientation);

    if (objectr.mass == 0.0f) {
        c->invertMass = 0.0f; //неподвіжне тіло
        c->invInertiaTensorBody = Matrix{0};
    }
    else {
        c->invertMass = 1.0f / objectr.mass;

        if (objectr.type == PhysicsObject::Type::box) {
            c->invInertiaTensorBody = CalculBoxInertia(objectr.mass, objectr.halfSize);
        }
        else if (objectr.type == PhysicsObject::Type::kryg) {
            c->invInertiaTensorBody = CalcSphereInertia(objectr.mass, objectr.radius);
        }
        else if (objectr.type == PhysicsObject::Type::compound) {
            c->invInertiaTensorBody = CalculBoxInertia(objectr.mass,Vector3{0.5f, 1.0f, 0.5f});
        }
    }

    // I_world^-1 = R * I_body^-1 * R^T
    Matrix R = QuaternionToMatrix(c->orientation);
    Matrix Rt = MatrixTranspose(R);
    c->invInertiaTensorWorld =  MatrixMultiply(MatrixMultiply(Rt, c->invInertiaTensorBody), R);

    auto* result = c.get();
    _body.push_back(std::move(c));
    //_nodes.clear(); //це просто нове тіло якшо з'явилось то шаг перестраюєм
    //_candidates.clear(); //очищаєм старий спісок
    return result; //NOLINT
}

void PhysicsWorld::DestroyBody(PhyscBody *body) {
    const auto it  = std::ranges::find_if(_body, [body](const auto& candidate) {
       return candidate.get() == body;
    });
    if (it == _body.end()) {
        return;
    }
    auto dynamicIt = _dynEntries.find(body->id);
    if (dynamicIt != _dynEntries.end()) {
        _dynamicBVH.Remove(dynamicIt->second.leaf);
        _dynEntries.erase(dynamicIt);
    }

    const BodyId removeId = (*it)->id;

    for (const auto&[fst, snd] : _previousContacts) {
        if (fst == removeId || snd == removeId) {
            _collisionEvents.push_back({CollisionEventType::End, fst, snd});
        }
    }
    const auto involvesRemovedBody = [removeId](const ContactKey& pair) {
      return pair.first == removeId || pair.second == removeId;
    };
    std::erase_if(_previousContacts, involvesRemovedBody);
    std::erase_if(_currentContacts, involvesRemovedBody);

    _contacts.clear();
    _candidates.clear();
    _nodes.clear();
    _body.erase(it);
}

void PhysicsWorld::ApplyForce(PhyscBody *body, const Vector3 &force) {
    if (!body || body->invertMass == 0.0f) { //неподвіжне тіло + пустий показник це не то
        return;
    }
    body->force = Vector3Add(body->force, force);
}

void PhysicsWorld::ApplyImpulse(PhyscBody *body, const Vector3 &impulse) { //одразу зм швидність, тіпа толчка. наскільки зм скорость залежить від маси
    if (!body || body->invertMass == 0.0f) {
        return;
    }
    Vector3 deltVelocity = Vector3Scale(impulse, body->invertMass);
    body->velocity = Vector3Add(body->velocity, deltVelocity);
}


//------------------------
//тут вже кроки п

void PhysicsWorld::Step(float dt) {
    if (dt <= 0.0f) {
        return;
    }

    _accumulator += std::min(dt, 0.25f);

    int steps = 0;
    while (_accumulator >= kFixedDt && steps < kMaxSubSteps) {
        StepFixed(kFixedDt);
        _accumulator -= kFixedDt;
        ++steps;
    }
    if (steps == kMaxSubSteps) {
        _accumulator = 0.0f; //не наздоганяєм краще сповільнитись
    }
}

void PhysicsWorld::StepFixed(const float dt) {
    _currentContacts.clear();

    //сили -> швидкості (позицій тут нема поки шо вони там потом)
    for (auto& c : _body) {
        if (c->invertMass > 0.0f) {
            const Vector3 acc = Vector3Add(gravity, Vector3Scale(c->force, c->invertMass));
            c->velocity = Vector3Add(c->velocity, Vector3Scale(acc, dt));

            const Vector3 angAcc = Vector3Transform(c->torque, c->invInertiaTensorWorld);
            c->angularVelocity = Vector3Add(c->angularVelocity, Vector3Scale(angAcc, dt));

            c->velocity = Vector3Scale(c->velocity, 1.0f / (1.0f + dt * kLinearDamping));
            c->angularVelocity = Vector3Scale(c->angularVelocity, 1.0f / (1.0f + dt * kAngularDamping));
        }
        c->force = {0.0f, 0.0f, 0.0f};
        c->torque = {0.0f, 0.0f, 0.0f};
    }

    //пошук контактів і тд
    BroadPhase();
    _contacts.clear();

    for (const auto& pair : _candidates) {
        if (pair.first->invertMass == 0.0f && pair.second->invertMass == 0.0f) {
            continue; //статика про статику - нікому не цікаво
        }
        const auto typA = pair.first->config.type;
        const auto typB = pair.second->config.type;

        if (typA == PhysicsObject::Type::compound || typB == PhysicsObject::Type::compound) {
            ResolveCompoundPair(pair);
            continue;
        }

        if (typA == PhysicsObject::Type::kryg && typB == PhysicsObject::Type::kryg) {
            ResolveSpherePair(pair);
        }
        else if (typA == PhysicsObject::Type::box && typB == PhysicsObject::Type::box) {
            ResolveBoxPair(pair);
        }
        else if (typA == PhysicsObject::Type::box && typB == PhysicsObject::Type::kryg) {
            ResolveBoxSphere(pair);
        }
        else if (typA == PhysicsObject::Type::kryg && typB == PhysicsObject::Type::box) {
            ResolveBoxSphere(pair);
        }
        else {
            ResolveConvexPair(pair);
        }
    }

    PrepareContacts(dt);
    SolveContacts();

    for (auto& c : _body) {
        if (c->invertMass <= 0.0f) {
            continue;
        }
        c->position = Vector3Add(c->position, Vector3Scale(c->velocity, dt));

        // q' = q + 0.5 * dt * (w * q)
        const Quaternion wQ = {c->angularVelocity.x, c->angularVelocity.y, c->angularVelocity.z, 0.0f};
        const Quaternion dq = QuaternionMultiply(wQ, c->orientation);
        c->orientation = QuaternionNormalize(QuaternionAdd(c->orientation, QuaternionScale(dq, dt * 0.5f)));

        const Matrix R = QuaternionToMatrix(c->orientation);
        const Matrix Rt = MatrixTranspose(R);
        c->invInertiaTensorWorld = MatrixMultiply(MatrixMultiply(Rt, c->invInertiaTensorBody), R);
    }

    FinishContactEvents();
}

std::vector<PhysicsWorld::CollisionEvent> PhysicsWorld::ConsumeCollisionEvents() {
    std::vector<CollisionEvent> events;
    events.swap(_collisionEvents);
    return events;
}

PhysicsWorld::RayHit PhysicsWorld::Raycast(Ray ray) const {
    RayHit closestHit;
    if (Vector3LengthSqr(ray.direction) == 0.0f) {
        return closestHit;
    }
    ray.direction = Vector3Normalize(ray.direction);

    for (const auto &c : _body) {
        const auto& config = c->config;
        RayCollision hit{};

        if (config.type == PhysicsObject::Type::kryg) {
            hit = GetRayCollisionSphere(ray, c->position, config.radius);
        }
        else if (config.type == PhysicsObject::Type::box) {

            const Quaternion inv = QuaternionInvert(c->orientation);
            const Ray local{
                Vector3RotateByQuaternion(Vector3Subtract(ray.position, c->position), inv),
                Vector3RotateByQuaternion(ray.direction, inv)
            };
            const BoundingBox box{Vector3Negate(config.halfSize), config.halfSize};
            hit = GetRayCollisionBox(local, box);
            if (hit.hit) {
                hit.point = Vector3Add(c->position, Vector3RotateByQuaternion(hit.point, c->orientation));
                hit.normal = Vector3RotateByQuaternion(hit.normal, c->orientation);
            }
        }
        if (hit.hit && hit.distance >= 0.0f && (!closestHit.body || hit.distance < closestHit.collision.distance)) {
            closestHit = {c.get(), hit};
        }
    }
    return closestHit;
}

double PhysicsWorld::BroadPhaseStats::AverageMs() const {
    if (samples)
        return totalMs / samples; //NOLINT
    else
        return 0.0;
}

double PhysicsWorld::BroadPhaseStats::AveragePairs() const {
    return samples ? totalPairs / samples : 0.0; //NOLINT
}

void PhysicsWorld::SetDynamicBroadPhase(bool enabled) {
    _useDynamicBVH = enabled;
    _broadStats = {};
    _broadWarmup = 120;
}

bool PhysicsWorld::UsesDynamicBroadPhase() const {
    return _useDynamicBVH;
}

const PhysicsWorld::BroadPhaseStats& PhysicsWorld::GetBroadPhaseStats() const {
    return _broadStats;
}

void PhysicsWorld::UpdateBroadPhaseForBenchmark() {
    BroadPhase();
}
