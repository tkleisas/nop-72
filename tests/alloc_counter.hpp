#pragma once

#include <cstddef>

namespace test {

void setAllocationCounting(bool enabled);
std::size_t allocationCount();

}  // namespace test
