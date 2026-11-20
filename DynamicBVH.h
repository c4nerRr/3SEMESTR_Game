//
// Created by c4ner on 11/6/2026.
//

#ifndef INC_1_SEMESTR_DYNAMICBVH_H
#define INC_1_SEMESTR_DYNAMICBVH_H
#include <cstdint>
#include <vector>

#include "raylib.h"


class DynamicBVH {
    static constexpr int kNull = -1; //такого вузла нема
    int _root = kNull;
    int _freeList = kNull; //індекс першого вільного
    int AllocateNode();
    void FreeNode(int node);

    float _margin; //запас розміру около кожного листа
    void InsertLeaf(int leaf); //кидає лист в дерево
    void DetachLeaf(int leaf); //від'єднує лист
    void Refit(int index);//перерах границі і висоту кожного листа
    void FixUpwards(int index); //виправляє узли по путі от індекса до корня
    int RotateUp(int child); //піднімає дитя над родітєлєм
    int Balance(int index); //відновлює баланс + корень виправленого піддерева

    public:
    explicit DynamicBVH(float margin = 0.1f);
    ~DynamicBVH();
    using BodyId = std::uint64_t;
    int Insert(BodyId bodyId, const BoundingBox& bounds);
    void Remove(int leaf);
    bool Update(int leaf, const BoundingBox& bounds);
    void GetPairs(std::vector<std::pair<BodyId, BodyId>>& result) const;

    struct Node {
        BoundingBox bound{};
        int parent = kNull;  //родітель
        int left = kNull; //індекс першого чайлд
        int right = kNull; //друге

        int height = 0; //лист, якшо вільний то буде -1
        BodyId body = 0; //у листа айдішка фіз тіла, там де вн вузли то неюзабельно

        int nextFree = kNull;
        [[nodiscard]]bool IsLeaf() const;
    };

    std::vector<Node> _nodes; //всі вузли дерева

    void Clear();
};


#endif //INC_1_SEMESTR_DYNAMICBVH_H
