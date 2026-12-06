/* Bounded in-game contact/presentation policy. GPL-3.0-only. */
#ifndef BTW_NATIVE_STATE231_HPP
#define BTW_NATIVE_STATE231_HPP
#include <algorithm>
#include <cmath>
#include <string_view>

namespace MWMechanics::Btw227
{
    enum class PairRole { None, ClinchHold, ClinchReact, FinishStrike, FinishVictim };
    inline bool isClinch(PairRole r) { return r==PairRole::ClinchHold||r==PairRole::ClinchReact; }
    inline bool isFinish(PairRole r) { return r==PairRole::FinishStrike||r==PairRole::FinishVictim; }
    inline float pairDuration(PairRole r) { return isClinch(r)?.45f:isFinish(r)?.65f:0.f; }
    inline const char* pairGroup(PairRole r)
    {
        switch(r)
        {
        case PairRole::ClinchHold:return "btw_clinch_hold231";
        case PairRole::ClinchReact:return "btw_clinch_react231";
        case PairRole::FinishStrike:return "btw_finish_strike231";
        case PairRole::FinishVictim:return "btw_finish_victim231";
        default:return "";
        }
    }
    inline PairRole pairRole(std::string_view name)
    {
        for(auto r:{PairRole::ClinchHold,PairRole::ClinchReact,PairRole::FinishStrike,PairRole::FinishVictim})
            if(name==pairGroup(r))return r;
        return PairRole::None;
    }
    struct PairLease
    {
        PairRole role=PairRole::None;
        float remaining=0.f;
        bool visual=false,network=false;
        bool active() const {return role!=PairRole::None&&remaining>0.f;}
        bool locks() const {return active()&&role!=PairRole::FinishVictim;}
        void clear(){*this=PairLease{};}
        void begin(PairRole next){role=next;remaining=pairDuration(next);visual=network=active();}
        void advance(float dt)
        {
            if(!std::isfinite(dt)||dt<0.f||dt>.25f){clear();return;}
            remaining=std::max(0.f,remaining-dt);
            if(!active())clear();
        }
        PairRole take(bool& pending)
        {
            if(!active()||!pending)return PairRole::None;
            pending=false;return role;
        }
        PairRole takeVisual(){return take(visual);}
        PairRole takeNetwork(){return take(network);}
    };
    inline bool beginPair(PairLease& a,PairLease& b,PairRole first,PairRole second)
    {
        const bool valid=(first==PairRole::ClinchHold&&second==PairRole::ClinchReact)||
            (first==PairRole::FinishStrike&&second==PairRole::FinishVictim);
        if(!valid||&a==&b||a.active()||b.active())return false;
        a.begin(first);b.begin(second);return true;
    }
    inline bool closeContact(float planarSquared,float height,float facingA,float facingB)
    {
        return std::isfinite(planarSquared)&&planarSquared>=0.f&&planarSquared<=96.f*96.f&&
            std::isfinite(height)&&std::abs(height)<=48.f&&
            facingA>=.25f&&facingA<=1.0001f&&facingB>=.50f&&facingB<=1.0001f;
    }
    // Brutal 0.4.4 Risk & Aggression entry rules. The two timers belong to
    // the same authority that owns the existing melee contact.
    inline float clinchEntryCost(float initiatingCooldown,float opponentCooldown,float current,float maximum)
    {
        if(!(initiatingCooldown<=0.f&&opponentCooldown<=0.f&&maximum>0.f&&maximum<1.e9f&&
            current>=maximum*.15f&&current<1.e9f))return 0.f;
        return maximum*.12f;
    }
    // Invoked only for the originally resolved normal melee attack, after
    // its armour/difficulty calculation. Never an independent hit or a
    // replica-side damage calculation. The bonus is at most 35% of remaining HP.
    struct FinishResult {float damage=0.f;bool executed=false;};
    inline FinishResult finishDamage(float damage,float current,float maximum,float fatigue,float fatigueMax)
    {
        if(!(std::isfinite(damage)&&damage>0.f&&damage<1.e6f&&
             std::isfinite(current)&&current>0.f&&std::isfinite(maximum)&&maximum>0.f&&maximum<1.e9f&&
             current<=maximum*.15f&&damage>=current*.65f&&std::isfinite(fatigue)&&
             std::isfinite(fatigueMax)&&fatigueMax>0.f&&fatigueMax<1.e9f&&
             fatigue>=fatigueMax*.20f&&fatigue<=fatigueMax))return {damage,false};
        return {std::max(damage,current),true};
    }
    // The ragdoll is a finite presentation over the original fall/get-up
    // timeline. It never owns the actor root or teleports a network replica.
    struct LivingPoseLease
    {
        float remaining=0.f;
        bool replicated=false;
        void begin(bool replica){remaining=.85f;replicated=replica;}
        bool active() const {return remaining>0.f;}
        void clear(){*this=LivingPoseLease{};}
        bool step(float dt,bool grant,bool alive,bool grounded,bool down)
        {
            if(!active()||!grant||!alive||!grounded||(!replicated&&!down)||
                !std::isfinite(dt)||dt<0.f||dt>.25f){clear();return false;}
            remaining=std::max(0.f,remaining-dt);
            return active();
        }
    };
}
#endif
