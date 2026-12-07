#include <sala/memblock.hpp>
#include <utility/invariants.hpp>
#include <cstring>
#include <vector>
#include <unordered_map>
#include <memory>
#include <cstdint>

namespace sala::detail {


static std::uint8_t* allocate_bytes(std::size_t const size, std::size_t const alignment)
{
    if (alignment == 0 || (alignment & (alignment - 1)) != 0)
        throw std::bad_alloc{};
    if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
        return static_cast<std::uint8_t*>(::operator new[](size, std::align_val_t{alignment}));
    return new std::uint8_t[size];
}


void MemBlockData::DeleteBytes::operator()(std::uint8_t* const ptr) const noexcept
{
    if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
        ::operator delete[](ptr, std::align_val_t{alignment});
    else
        delete[] ptr;
}


MemBlockData::MemBlockData(PointerModel* const pointer_model, MemPtr const start_addr, std::size_t const num_bytes, std::size_t const alignment)
    : pointer_model_{ pointer_model }
    , owned_{ start_addr == nullptr ? allocate_bytes(num_bytes, alignment) : nullptr, DeleteBytes{alignment} }
    , bytes{ start_addr == nullptr ? owned_.get() : start_addr }
    , count_{ num_bytes }
{
    if (owned_)
        pointer_model_->on_memblock_allocated(bytes, count_);
}


MemBlockData::~MemBlockData()
{
    if (owned_)
        pointer_model_->on_memblock_released(bytes, count_);
}


}

namespace sala {


MemBlock::MemBlock()
    : data_{}
{}


MemBlock::MemBlock(PointerModel* const pointer_model, MemPtr const start_addr, std::size_t const num_bytes, std::uint8_t const init_value)
    : MemBlock{ pointer_model, start_addr, num_bytes, init_value, 1U }
{}


MemBlock::MemBlock(PointerModel* const pointer_model, std::size_t const num_bytes, std::align_val_t const alignment)
    : MemBlock{ pointer_model, nullptr, num_bytes, 0xcd, static_cast<std::size_t>(alignment) }
{}


MemBlock::MemBlock(PointerModel* const pointer_model, MemPtr const start_addr, std::size_t const num_bytes,
                   std::uint8_t const init_value, std::size_t const alignment)
    : data_{ std::make_shared<detail::MemBlockData>(pointer_model, start_addr, num_bytes, alignment) }
{
    std::memset(start(), init_value, count());
}


std::size_t MemBlock::as_size() const
{
    switch (count())
    {
    case 1ULL: return (std::size_t)*start();
    case 2ULL: return (std::size_t)*(std::uint16_t*)start();
    case 4ULL: return (std::size_t)*(std::uint32_t*)start();
    case 8ULL: return (std::size_t)*(std::uint64_t*)start();
    default: UNREACHABLE(); return 0ULL;
    }
}


std::int64_t MemBlock::as_shift() const
{
    switch (count())
    {
    case 1ULL: return (std::int64_t)*start();
    case 2ULL: return (std::int64_t)*(std::int16_t*)start();
    case 4ULL: return (std::int64_t)*(std::int32_t*)start();
    case 8ULL: return (std::int64_t)*(std::int64_t*)start();
    default: UNREACHABLE(); return 0ULL;
    }
}


}
