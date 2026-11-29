// #pragma once

// #include "imetafactory.h"

// template<typename T>
// class MetaFactory
//     : public IMetaFactory
// {
// public:

//     void Construct(
//         void* memory) const override
//     {
//         new(memory) T();
//     }

//     void Destroy(
//         void* memory) const override
//     {
//         reinterpret_cast<T*>(
//             memory)->~T();
//     }

//     size_t Size() const override
//     {
//         return sizeof(T);
//     }
// };