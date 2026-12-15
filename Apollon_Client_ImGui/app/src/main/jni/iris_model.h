#pragma once
#include <algorithm>
#include <array>
#include <numeric>

// Algoritmo recuperado de ANALISIS_IRIS.md, secciones 18-20. Sin SDK/red.
namespace IrisModel {
    constexpr int Slots = 36;
    struct Inventory {
        std::array<int, Slots> count{};
        std::array<bool, Slots> empty{};
        int limit = 64;

        int total() const { return std::accumulate(count.begin(), count.end(), 0); }
        int capacity() const {
            int result = 0;
            for (int i = 0; i < Slots; ++i)
                result += empty[i] ? limit : (count[i] > 0 ? std::max(0, limit - count[i]) : 0);
            return result;
        }
        int source(int preferred) const {
            if (preferred >= 0 && preferred < Slots && count[preferred] > 0) return preferred;
            const auto it = std::max_element(count.begin(), count.end());
            return *it > 0 ? int(it - count.begin()) : -1;
        }
        void giveBack(int amount) {
            for (int i = 0; i < Slots && amount > 0; ++i) {
                if (count[i] <= 0 || count[i] >= limit) continue;
                const int n = std::min(amount, limit - count[i]);
                count[i] += n; amount -= n;
            }
            for (int i = 0; i < Slots && amount > 0; ++i) {
                if (!empty[i]) continue;
                empty[i] = false;
                const int n = std::min(amount, limit);
                count[i] = n; amount -= n;
            }
        }
        void park(int slot, int amount) {
            count[slot] -= amount;
            if (!count[slot]) empty[slot] = true;
            giveBack(amount);
            giveBack(amount);
        }
    };
    struct ClipboardCapacity {
        int free = 0;
        int returned = 0;
        void park(int amount, bool same, bool exhausted, int limit) {
            const int released = same ? amount : (exhausted ? limit : 0);
            const int accepted = std::min(2 * amount, free + released);
            free += released - accepted;
            returned += accepted;
        }
    };
}
