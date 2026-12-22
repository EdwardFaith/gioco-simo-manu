#pragma once
namespace EyeRoadRules
{
enum class Outcome { Travel, Regroup, Complete, Lost };
inline Outcome Escort(int alive,int arrived,float farthest,float away,float playerDistance,float radius)
{
    if (alive<=0 || away>24.f) { return Outcome::Lost; }
    if (farthest>2400.f) { return Outcome::Regroup; }
    if (playerDistance<radius && arrived==alive) { return Outcome::Complete; }
    return Outcome::Travel;
}
inline int Reward(int saved) { return saved>0?18*saved:0; }
inline bool Eligible(bool safe,bool ambush,int count,bool duplicate)
{
    return !duplicate && count<4 && !(safe && ambush);
}
inline float Lock(float current,float dt,bool visible,bool aligned)
{
    return visible && aligned ? current+dt : 0.f;
}
constexpr float Warning=1.55f;
}
