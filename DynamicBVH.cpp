//
// Created by c4ner on 11/6/2026.
//

#include "DynamicBVH.h"

#include "raymath.h"

namespace {
    BoundingBox MergeBox(const BoundingBox& a, const BoundingBox& b) {
        return {Vector3Min(a.min, b.min),Vector3Max(a.max, b.max)};
    }

    float BoxArea(const BoundingBox& box) {
        const Vector3 size = Vector3Subtract(box.max, box.min);
        return 2.0f * (size.x * size.y +size.x * size.z +size.y * size.z);
    }
    bool ContainsBox(const BoundingBox& outer, const BoundingBox& inner) {
        return outer.min.x <= inner.min.x &&outer.min.y <= inner.min.y &&outer.min.z <= inner.min.z &&outer.max.x >= inner.max.x &&outer.max.y >= inner.max.y &&outer.max.z >= inner.max.z;
    }
    BoundingBox FatBox(const BoundingBox& box, float margin) {
        const Vector3 extra{margin, margin, margin};

        return {Vector3Subtract(box.min, extra),Vector3Add(box.max, extra)};
    }
}



inline bool DynamicBVH::Node::IsLeaf() const {
    return height == 0;
}

int DynamicBVH::AllocateNode() {
    if (_freeList != kNull) {
        const int index = _freeList;
        _freeList = _nodes[index].nextFree; //початком списку став наступний вільний слот
        _nodes[index] = Node{};
        return index;
    }
    _nodes.emplace_back(); //при умові якщо вільних нема, тоді додаємо новий
    return static_cast<int>( _nodes.size()) - 1;
}

void DynamicBVH::FreeNode(int node) {
    _nodes[node] = Node{};
    _nodes[node].height = -1;
    _nodes[node].nextFree = _freeList;
    _freeList = node;
}

void DynamicBVH::InsertLeaf(int leaf) {
    if (_root == kNull) {
        _root = leaf;
        _nodes[leaf].parent = kNull;
        return;
    }
    int sibling = _root;
    while (!_nodes[sibling].IsLeaf()) {
        const int left = _nodes[sibling].left;
        const int right = _nodes[sibling].right;

        const float leftCost = BoxArea(MergeBox(_nodes[left].bound, _nodes[leaf].bound)) - BoxArea(_nodes[left].bound);
        const float rightCost = BoxArea(MergeBox(_nodes[right].bound, _nodes[leaf].bound)) - BoxArea(_nodes[right].bound);
        sibling = leftCost < rightCost ? left : right; //туди, де грані увєлічуюця менше
    }
    const int oldParent = _nodes[sibling].parent; //запам'ятову минуле місце найденного сусіда
    const int newParent = AllocateNode(); //створюємо общєго родітеля для сосєда і нового листа
    _nodes[newParent].parent = oldParent;
    _nodes[newParent].left = sibling;
    _nodes[newParent].right = leaf;
    _nodes[newParent].height = 1;
    _nodes[sibling].parent = newParent;
    _nodes[leaf].parent = newParent;
    if (oldParent == kNull) {
        _root = newParent;
    }
    else if (_nodes[oldParent].left == sibling) {
        _nodes[oldParent].left = newParent;
    }
    else {
        _nodes[oldParent].right = newParent;
    }
    FixUpwards(newParent);
}

void DynamicBVH::DetachLeaf(int leaf) {
    if (leaf == _root) {
        _root = kNull;
        _nodes[leaf].parent = kNull;
        return;
    }
    const int parent = _nodes[leaf].parent;
    const int grand = _nodes[parent].parent;
    const int sibling = _nodes[parent].left == leaf ? _nodes[parent].right : _nodes[parent].left;

    if (grand == kNull) {
        _root = sibling;
        _nodes[sibling].parent = kNull;
    }
    else {
        if (_nodes[grand].left == parent) {
            _nodes[grand].left = sibling;
        }
        else {
            _nodes[grand].right = sibling;
        }
        _nodes[sibling].parent = grand;
    }
    _nodes[leaf].parent = kNull;
    FreeNode(parent);
    if (grand != kNull) {
        FixUpwards(grand);
    }
}

void DynamicBVH::Refit(int index) {
    auto& node = _nodes[index]; //беру вузол який треба обновити

    if (node.IsLeaf()) {
        return;
    }
    const auto& left = _nodes[node.left];
    const auto& right = _nodes[node.right];

    node.bound = MergeBox(left.bound, right.bound);
    node.height = 1+ std::max(left.height, right.height);
}

void DynamicBVH::FixUpwards(int index) {
    while (index != kNull) {
        Refit(index);
        index = Balance(index);
        index = _nodes[index].parent;
    }
}

int DynamicBVH::RotateUp(int child) {
    const int parent = _nodes[child].parent; //вузел, над яким треба підняти дитя

    const int grand = _nodes[parent].parent; //це старий родітель всего міняємого піддерева

    if (_nodes[parent].left == child) {
        const int middle = _nodes[child].right; //підняти правого дитя вище
        _nodes[parent].left = middle;
        _nodes[middle].parent = parent;
        _nodes[child].right = parent; //старий родітель стає правим дитям поднятого вузла
    }
    else {
        const int middle = _nodes[child].left;
        _nodes[parent].right = middle;
        _nodes[middle].parent = parent;
        _nodes[child].left = parent;
    }
    _nodes[parent].parent = child; //минулий батько тепер під поднятим дитям
    _nodes[child].parent = grand;
    if (grand == kNull) {
        _root = child;
    }
    else if (_nodes[grand].left == parent) {
        _nodes[grand].left = child;
    }
    else {
        _nodes[grand].right = child;
    }
    Refit(parent);
    Refit(child);
    return child;
}

int DynamicBVH::Balance(int index) {
    if (_nodes[index].IsLeaf()) {
        return index;
    }
    const int left = _nodes[index].left;
    const int right = _nodes[index].right;

    const int difference =_nodes[right].height - _nodes[left].height;

    if (difference > 1) {
        const int rl = _nodes[right].left;
        const int rr = _nodes[right].right;

        if (_nodes[rl].height > _nodes[rr].height) {
            RotateUp(rl);
        }
        return RotateUp(_nodes[index].right);
    }

    if (difference < -1) {
        const int ll = _nodes[left].left;
        const int lr = _nodes[left].right;

        if (_nodes[lr].height > _nodes[ll].height) {
            RotateUp(lr);
        }

        return RotateUp(_nodes[index].left);
    }
    return index;
}

DynamicBVH::DynamicBVH(float margin) : _margin(std::max(0.0f, margin)) {

}

DynamicBVH::~DynamicBVH() = default;

int DynamicBVH::Insert(BodyId bodyId, const BoundingBox &bounds) {
    const int leaf = AllocateNode();
    _nodes[leaf].body = bodyId;
    _nodes[leaf].bound = FatBox(bounds, _margin);
    InsertLeaf(leaf);
    return leaf;
}

void DynamicBVH::Remove(int leaf) {
    DetachLeaf(leaf);
    FreeNode(leaf);
}

bool DynamicBVH::Update(int leaf, const BoundingBox &bounds) { //пєрєместіть
    if (ContainsBox(_nodes[leaf].bound, bounds)) {
        return false;
    }
    DetachLeaf(leaf);
    _nodes[leaf].bound = FatBox(bounds, _margin);
    InsertLeaf(leaf);
    return true;
}

void DynamicBVH::GetPairs(std::vector<std::pair<BodyId, BodyId>> &result) const { //получіть потенц. пари
    result.clear(); //це пари з минулго кроку
    if (_root == kNull) {
        return;
    }

    std::vector<int> stack; //для обходу дерева
    for (int i = 0; i < static_cast<int>(_nodes.size()); ++i) {
        if (!_nodes[i].IsLeaf()) {
            continue;
        }
        const auto& leaf = _nodes[i];
        stack.clear();
        stack.push_back(_root);

        while (!stack.empty()) {
            const int index = stack.back();
            stack.pop_back();

            if (index == i) {
                continue;
            }

            const auto& node = _nodes[index];
            if (!CheckCollisionBoxes(leaf.bound, node.bound)) {
                continue; //якщо границі не пересічні
            }

            if (node.IsLeaf()) {
                if (leaf.body < node.body) {
                    result.emplace_back(leaf.body, node.body);
                }
            }
            else {
                stack.push_back(node.left);
                stack.push_back(node.right);
            }
        }
    }
}

void DynamicBVH::Clear() {
    _nodes.clear();
    _root = kNull;
    _freeList = kNull;
}
