// Benchmarks of push_back and emplace_back for std::vector and boost::circular_buffer.

// Copyright 2026 Nigel Stewart
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#include <boost/circular_buffer.hpp>
#include <boost/lockfree/spsc_queue.hpp>

#include <benchmark/benchmark.h>

#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

namespace {

// The constructor arguments of a value of type T for element i. The strings are longer than the
// small string buffer, so that constructing or copying one allocates.
template <class T>
struct ctor_args;

template <>
struct ctor_args<size_t> {
    static std::tuple<size_t> get(std::int64_t i) { return std::tuple<size_t>(static_cast<size_t>(i)); }
};

template <>
struct ctor_args<std::string> {
    static std::tuple<std::size_t, char> get(std::int64_t i) {
        return std::tuple<std::size_t, char>(32, static_cast<char>('a' + i % 26));
    }
};

template <class T>
T make_value(std::int64_t i) {
    return std::make_from_tuple<T>(ctor_args<T>::get(i));
}

//  std::vector push_back

template <class T>
void vector_push_back(benchmark::State& state) {
    const std::int64_t n = state.range(0);
    const T value = make_value<T>(n);
    std::vector<T> v;
    v.reserve(static_cast<std::size_t>(n));
    for (auto _ : state) {
        for (std::int64_t i = 0; i < n; ++i)
            v.push_back(value);
        benchmark::DoNotOptimize(v.data());
        v.clear();
    }
    state.SetItemsProcessed(state.iterations() * n);
}

// boost::circular_buffer push_back

template <class T>
void circular_buffer_push_back(benchmark::State& state) {
    const std::int64_t n = state.range(0);
    const T value = make_value<T>(n);
    boost::circular_buffer<T> cb(static_cast<std::size_t>(n));
    for (auto _ : state) {
        for (std::int64_t i = 0; i < n; ++i)
            cb.push_back(value);
        benchmark::DoNotOptimize(cb.linearize());
        cb.clear();
    }
    state.SetItemsProcessed(state.iterations() * n);
}

// boost::lockfree::spsc_queue push_back

template <class T>
void spsc_queue_push(benchmark::State& state) {
    const std::int64_t n = state.range(0);
    const T value = make_value<T>(n);
    boost::lockfree::spsc_queue<T> cb(static_cast<std::size_t>(n));
    for (auto _ : state) {
        for (std::int64_t i = 0; i < n; ++i)
            cb.push(value);
        cb.reset();
    }
    state.SetItemsProcessed(state.iterations() * n);
}


// Fill a reserved std::vector with n elements constructed in place, then clear it.
template <class T>
void vector_emplace_back(benchmark::State& state) {
    const std::int64_t n = state.range(0);
    const auto args = ctor_args<T>::get(n);
    std::vector<T> v;
    v.reserve(static_cast<std::size_t>(n));
    for (auto _ : state) {
        for (std::int64_t i = 0; i < n; ++i)
            std::apply([&v](const auto&... a) { v.emplace_back(a...); }, args);
        benchmark::DoNotOptimize(v.data());
        v.clear();
    }
    state.SetItemsProcessed(state.iterations() * n);
}

// circular_buffer has no emplace_back. The nearest equivalent constructs a temporary and moves it in.
// Fill an empty circular_buffer of capacity n with n such elements, then clear it.
template <class T>
void circular_buffer_push_back_temporary(benchmark::State& state) {
    const std::int64_t n = state.range(0);
    const auto args = ctor_args<T>::get(n);
    boost::circular_buffer<T> cb(static_cast<std::size_t>(n));
    for (auto _ : state) {
        for (std::int64_t i = 0; i < n; ++i)
            std::apply([&cb](const auto&... a) { cb.push_back(T(a...)); }, args);
        benchmark::DoNotOptimize(cb.linearize());
        cb.clear();
    }
    state.SetItemsProcessed(state.iterations() * n);
}


// Push n elements into a full circular_buffer of capacity n, so that each one overwrites the front.
template <class T>
void circular_buffer_push_back_full(benchmark::State& state) {
    const std::int64_t n = state.range(0);
    const T value = make_value<T>(n);
    boost::circular_buffer<T> cb(static_cast<std::size_t>(n), static_cast<std::size_t>(n), value);
    for (auto _ : state) {
        for (std::int64_t i = 0; i < n; ++i)
            cb.push_back(value);
        benchmark::DoNotOptimize(cb.array_one().first);
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * n);
}

// Fill an empty circular_buffer of capacity n with n elements, then clear it.
template <class T>
void circular_buffer_push_front(benchmark::State& state) {
    const std::int64_t n = state.range(0);
    const T value = make_value<T>(n);
    boost::circular_buffer<T> cb(static_cast<std::size_t>(n));
    for (auto _ : state) {
        for (std::int64_t i = 0; i < n; ++i)
            cb.push_front(value);
        benchmark::DoNotOptimize(cb.linearize());
        cb.clear();
    }
    state.SetItemsProcessed(state.iterations() * n);
}

// Push n elements into a full circular_buffer of capacity n, so that each one overwrites the front.
template <class T>
void circular_buffer_push_front_full(benchmark::State& state) {
    const std::int64_t n = state.range(0);
    const T value = make_value<T>(n);
    boost::circular_buffer<T> cb(static_cast<std::size_t>(n), static_cast<std::size_t>(n), value);
    for (auto _ : state) {
        for (std::int64_t i = 0; i < n; ++i)
            cb.push_front(value);
        benchmark::DoNotOptimize(cb.array_one().first);
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * n);
}

const std::int64_t min_size = 1000000;
const std::int64_t max_size = 1000000;

} // namespace

BENCHMARK_TEMPLATE(vector_push_back, size_t)->RangeMultiplier(10)->Range(min_size, max_size);
BENCHMARK_TEMPLATE(circular_buffer_push_back, size_t)->RangeMultiplier(10)->Range(min_size, max_size);
BENCHMARK_TEMPLATE(spsc_queue_push, size_t)->RangeMultiplier(10)->Range(min_size, max_size);

// BENCHMARK_TEMPLATE(circular_buffer_push_back_full, size_t)->RangeMultiplier(10)->Range(min_size, max_size);

// BENCHMARK_TEMPLATE(circular_buffer_push_front, size_t)->RangeMultiplier(10)->Range(min_size, max_size);
// BENCHMARK_TEMPLATE(circular_buffer_push_front_full, size_t)->RangeMultiplier(10)->Range(min_size, max_size);


// BENCHMARK_TEMPLATE(vector_emplace_back, size_t)->RangeMultiplier(10)->Range(min_size, max_size);
// BENCHMARK_TEMPLATE(circular_buffer_push_back_temporary, size_t)->RangeMultiplier(10)->Range(min_size, max_size);

// BENCHMARK_TEMPLATE(vector_push_back, std::string)->RangeMultiplier(10)->Range(min_size, max_size);
// BENCHMARK_TEMPLATE(circular_buffer_push_back, std::string)->RangeMultiplier(10)->Range(min_size, max_size);
// BENCHMARK_TEMPLATE(circular_buffer_push_back_full, std::string)->RangeMultiplier(10)->Range(min_size, max_size);
// BENCHMARK_TEMPLATE(vector_emplace_back, std::string)->RangeMultiplier(10)->Range(min_size, max_size);
// BENCHMARK_TEMPLATE(circular_buffer_push_back_temporary, std::string)->RangeMultiplier(10)->Range(min_size, max_size);
