#pragma once
#include <optional>
#include <vector>

template<typename T>
class Repository {
public:
    virtual ~Repository() = default;
    virtual void save(const T& obj) = 0;
    virtual std::optional<T> findById(int id) = 0;
    virtual std::vector<T> findAll() = 0;
};
