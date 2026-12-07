#include <sala/interpreter.hpp>
#include <sala/streaming.hpp>
#include <sstream>
#include <stdexcept>

namespace {

using namespace sala;
using Op = Instruction::Opcode;
using D = Instruction::Descriptor;

void check_allocation(unsigned bits, std::uint64_t alignment, std::uint64_t size, bool success)
{
    Program original;
    original.set_num_cpu_bits(bits);
    original.set_entry_function(1);
    for (auto value : {alignment, size})
    {
        auto& constant = original.push_back_constant();
        for (unsigned byte = 0; byte < bits / 8; ++byte)
            constant.push_back_byte(static_cast<std::uint8_t>(value >> (byte * 8)));
    }
    original.push_back_static_variable().set_num_bytes(bits / 8);
    original.push_back_static_variable().set_num_bytes(bits / 8);
    original.push_back_function(Program::static_initializer_name()).push_back_basic_block()
        .push_back_instruction().set_opcode(Op::RET);
    auto& block = original.push_back_function("main").push_back_basic_block();
    auto& alloc = block.push_back_instruction();
    alloc.set_opcode(Op::ALIGNED_MALLOC);
    alloc.push_back_operand(0, D::STATIC);
    alloc.push_back_operand(0, D::CONSTANT);
    alloc.push_back_operand(1, D::CONSTANT);
    auto& address = block.push_back_instruction();
    address.set_opcode(Op::P2I);
    address.set_modifier(Instruction::Modifier::UNSIGNED);
    address.push_back_operand(1, D::STATIC);
    address.push_back_operand(0, D::STATIC);
    auto& release = block.push_back_instruction();
    release.set_opcode(Op::FREE);
    release.push_back_operand(0, D::STATIC);
    block.push_back_instruction().set_opcode(Op::RET);

    std::stringstream stream;
    stream << original;
    Program program;
    stream >> program;
    ExecState state{&program, 100000};
    Sanitizer sanitizer{&state};
    ExternCode external{&state, &sanitizer};
    Interpreter interpreter{&state, &external, {&sanitizer}};
    interpreter.step(); // static initializer
    auto const before = state.pointer_model()->num_allocated_bytes();
    interpreter.step(); // ALIGNED_MALLOC
    interpreter.step(); // P2I in the guest pointer model
    auto const base = state.static_segment()[0].read<MemPtr>();
    auto const guest = state.static_segment()[1].as_size();
    if (success)
    {
        if (!base || !guest || guest % alignment || state.heap_segment().at(base).count() != size ||
            !sanitizer.is_memory_valid(base + size - 1, 1))
            throw std::runtime_error("incorrect guest allocation");
    }
    else if (base || guest || !state.heap_segment().empty())
        throw std::runtime_error("expected NULL with no allocation");

    interpreter.run();
    if (state.termination() != ExecState::Termination::NORMAL || !state.heap_segment().empty() ||
        state.pointer_model()->num_allocated_bytes() != before)
        throw std::runtime_error("FREE did not release the allocation");
}

} // namespace

int main()
{
    for (unsigned bits : {32U, 64U})
    {
        check_allocation(bits, 1, 3, true);
        check_allocation(bits, 4096, 8192, true);
        check_allocation(bits, 0, 4096, false);
        check_allocation(bits, 3, 6, false);
        check_allocation(bits, 4096, 4097, false);
        check_allocation(bits, 16, 0, false);
        check_allocation(bits, 16, 100000, false); // execution memory limit
    }
    check_allocation(32, 4096, 81920, false); // outside the segment:offset model
    check_allocation(64, 4096, 81920, true);
}
