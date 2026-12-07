#include "random_generator.h"

#include <stdexcept>

namespace robots {

RandomGenerator::RandomGenerator() {
	std::random_device source;
	generator_.seed(source());
}

int RandomGenerator::GetInt(int min_value, int max_value) {
	if (min_value > max_value) {
		throw std::invalid_argument("Invalid random range");
	}

	std::uniform_int_distribution<int> numbers(min_value, max_value);

	return numbers(generator_);
}

} 