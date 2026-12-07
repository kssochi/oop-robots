#ifndef OOP_ROBOTS_ABILITY_KIND_H_
#define OOP_ROBOTS_ABILITY_KIND_H_

namespace robots {

enum class AbilityKind { kAreaStrike, kRangedStrike, kHeal, kTeleport, kCount };
enum class AbilityTarget { kNone, kRobot, kCell };

}  

#endif 