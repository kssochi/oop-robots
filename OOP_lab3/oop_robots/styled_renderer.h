#ifndef OOP_ROBOTS_STYLED_RENDERER_H_
#define OOP_ROBOTS_STYLED_RENDERER_H_
#include "console_renderer.h"
namespace robots {
class StyledRenderer : public ConsoleRenderer {
 public:
	StyledRenderer() { if (!LoadStyle("style.txt")) { Message("Invalid style file; using defaults."); } }
};
}
#endif
