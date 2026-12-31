#pragma once
// std::random_shuffle is gone from recent libc++; two collections still use it
#include <cstdlib>
#include <iterator>
#include <utility>
namespace std { template <class I> void random_shuffle(I a, I b) { for (auto n = b - a, i = n - 1; i > 0; --i) swap(a[i], a[rand() % (i + 1)]); } template <class I, class R> void random_shuffle(I a, I b, R&& r) { for (auto n = b - a, i = n - 1; i > 0; --i) swap(a[i], a[r(i + 1)]); } }
