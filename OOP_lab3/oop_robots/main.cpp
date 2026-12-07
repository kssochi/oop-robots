#include "application.h"
#include "styled_renderer.h"

int main() {
	robots::Application<robots::StyledRenderer, true> application;
	application.Run();
}
