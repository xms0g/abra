#pragma once
#define KERNEL_SIZE 9

static constexpr std::array<float, KERNEL_SIZE> blurKernel = {
	1.0 / 16, 2.0 / 16, 1.0 / 16,
	2.0 / 16, 4.0 / 16, 2.0 / 16,
	1.0 / 16, 2.0 / 16, 1.0 / 16
};

static constexpr std::array<float, KERNEL_SIZE> edgeKernel = {
	1, 1, 1,
	1, -8, 1,
	1, 1, 1
};

static constexpr std::array<float, KERNEL_SIZE> sharpenKernel = {
	-1, -1, -1,
	-1, 9, -1,
	-1, -1, -1
};