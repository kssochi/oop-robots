#ifndef OOP_ROBOTS_RANDOM_GENERATOR_H_
#define OOP_ROBOTS_RANDOM_GENERATOR_H_

#include <random>
#include <string>

namespace robots {

class RandomGenerator {
 public:
	RandomGenerator();
	explicit RandomGenerator(const std::string& state);
	std::string State() const;

	int GetInt(int min_value, int max_value);

 private:
	std::mt19937 generator_;
};

}

#endif
