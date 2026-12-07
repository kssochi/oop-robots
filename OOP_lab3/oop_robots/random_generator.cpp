#include "random_generator.h"

#include <stdexcept>
#include <sstream>

namespace robots {

RandomGenerator::RandomGenerator(const std::string& state) {
	std::istringstream random_input(state);
#if defined(__GLIBCXX__)

	unsigned long long word = 0;
	bool nonzero = false;
	for (std::size_t i = 0; i < std::mt19937::state_size; ++i) {
		if (!(random_input >> word) || word > std::mt19937::max()) {
			throw std::runtime_error("Invalid random state word");
		}
		nonzero = nonzero || word != 0;
	}
	if (!nonzero || !(random_input >> word) || word > std::mt19937::state_size) {
		throw std::runtime_error("Invalid random state index");
	}
	random_input.clear();
	random_input.seekg(0);
#endif
	std::string extra;
	if (!(random_input >> generator_) || (random_input >> extra) || !random_input.eof()) {
		throw std::runtime_error("Invalid random state");
	}
}

std::string RandomGenerator::State() const {
	std::ostringstream out;
	out << generator_;
	return out.str();
}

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
