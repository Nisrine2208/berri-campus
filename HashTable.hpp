// HashTable.hpp — Table de hachage générique écrite à la main.
//
// Principe : un tableau de « seaux » (buckets). La fonction de hachage
// transforme une clé en numéro de seau ; les clés qui tombent dans le même
// seau (collisions) sont rangées dans une liste chaînée (chaînage séparé).
// Quand le facteur de charge (éléments / seaux) dépasse 0,75, le nombre de
// seaux double et toutes les clés sont redistribuées (rehash).
//
// Complexités : recherche, insertion et suppression en O(1) en moyenne,
// O(n) au pire (toutes les clés dans le même seau).
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ensab {

/// Fonction de hachage djb2 (Dan Bernstein) : h = h * 33 + caractère.
struct Djb2Hash {
    std::uint64_t operator()(const std::string& s) const noexcept {
        std::uint64_t h = 5381;
        for (unsigned char c : s)
            h = ((h << 5) + h) + c; // h * 33 + c
        return h;
    }
    /// Variante pour les clés entières : mélange des bits (sinon 1, 2, 3...
    /// tomberaient dans des seaux consécutifs, ce qui va bien aussi).
    std::uint64_t operator()(int key) const noexcept {
        std::uint64_t x = static_cast<std::uint32_t>(key);
        x ^= x >> 16;
        x *= 0x45d9f3bULL;
        x ^= x >> 16;
        return x;
    }
};

template <class K, class V, class Hash = Djb2Hash>
class HashTable {
public:
    explicit HashTable(std::size_t initialBuckets = 1024)
        : buckets_(initialBuckets ? initialBuckets : 1) {}

    // La table possède ses nœuds : copie interdite, déplacement autorisé.
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    HashTable(HashTable&&) noexcept = default;
    HashTable& operator=(HashTable&&) noexcept = default;

    ~HashTable() { clear(); }

    /// Renvoie la valeur associée à `key` ; la crée (valeur par défaut) si absente.
    V& getOrInsert(const K& key) {
        if (V* v = find(key))
            return *v;
        if ((size_ + 1) * 4 > buckets_.size() * 3) // facteur de charge > 0,75
            rehash(buckets_.size() * 2);
        auto node = std::make_unique<Node>();
        node->key = key;
        std::size_t i = indexOf(key, buckets_.size());
        node->next = std::move(buckets_[i]); // insertion en tête de chaîne : O(1)
        buckets_[i] = std::move(node);
        ++size_;
        return buckets_[i]->value;
    }

    /// Pointeur vers la valeur, ou nullptr si la clé est absente.
    V* find(const K& key) {
        for (Node* n = buckets_[indexOf(key, buckets_.size())].get(); n; n = n->next.get())
            if (n->key == key)
                return &n->value;
        return nullptr;
    }
    const V* find(const K& key) const {
        return const_cast<HashTable*>(this)->find(key);
    }
    bool contains(const K& key) const { return find(key) != nullptr; }

    /// Supprime la clé. Renvoie false si elle n'existait pas.
    bool erase(const K& key) {
        std::unique_ptr<Node>* link = &buckets_[indexOf(key, buckets_.size())];
        while (*link) {
            if ((*link)->key == key) {
                std::unique_ptr<Node> removed = std::move(*link);
                *link = std::move(removed->next);
                --size_;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }

    /// Vide la table (libération itérative : pas de récursion sur les chaînes).
    void clear() {
        for (auto& head : buckets_) {
            while (head)
                head = std::move(head->next);
        }
        size_ = 0;
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    std::size_t bucketCount() const noexcept { return buckets_.size(); }
    double loadFactor() const noexcept {
        return static_cast<double>(size_) / static_cast<double>(buckets_.size());
    }

    /// Longueur de la plus longue chaîne (mesure la qualité du hachage).
    std::size_t longestChain() const {
        std::size_t best = 0;
        for (const auto& head : buckets_) {
            std::size_t len = 0;
            for (const Node* n = head.get(); n; n = n->next.get())
                ++len;
            if (len > best)
                best = len;
        }
        return best;
    }

    /// Nombre de seaux vides.
    std::size_t emptyBuckets() const {
        std::size_t count = 0;
        for (const auto& head : buckets_)
            count += head ? 0 : 1;
        return count;
    }

    /// Appelle f(clé, valeur) pour chaque élément.
    template <class F>
    void forEach(F&& f) const {
        for (const auto& head : buckets_)
            for (const Node* n = head.get(); n; n = n->next.get())
                f(n->key, n->value);
    }

    /// Mémoire occupée par la structure elle-même (seaux + nœuds), en octets.
    std::size_t structureBytes() const noexcept {
        return buckets_.size() * sizeof(std::unique_ptr<Node>) + size_ * sizeof(Node);
    }

private:
    struct Node {
        K key{};
        V value{};
        std::unique_ptr<Node> next;
    };

    std::vector<std::unique_ptr<Node>> buckets_;
    std::size_t size_ = 0;
    Hash hash_;

    std::size_t indexOf(const K& key, std::size_t count) const {
        return static_cast<std::size_t>(hash_(key) % count);
    }

    /// Redistribue tous les nœuds dans `newCount` seaux : O(n).
    /// Les nœuds sont déplacés, pas recopiés.
    void rehash(std::size_t newCount) {
        std::vector<std::unique_ptr<Node>> fresh(newCount);
        for (auto& head : buckets_) {
            while (head) {
                std::unique_ptr<Node> node = std::move(head);
                head = std::move(node->next);
                std::size_t i = indexOf(node->key, newCount);
                node->next = std::move(fresh[i]);
                fresh[i] = std::move(node);
            }
        }
        buckets_ = std::move(fresh);
    }
};

} // namespace ensab
