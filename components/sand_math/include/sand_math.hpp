#pragma once

#include <cstdint>

namespace sand {

class Adder {
   public:
    explicit Adder(int32_t base) : base_{base} {}

    int32_t add(int32_t x) const { return base_ + x; }
    int32_t base() const { return base_; }

   private:
    int32_t base_;
};

uint32_t factorial(uint32_t n);

}  // namespace sand
