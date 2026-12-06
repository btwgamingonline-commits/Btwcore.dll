/* Independent BTW source-level combat policy. GPL-3.0-only. */
#ifndef BTW_PARRY_POLICY227_HPP
#define BTW_PARRY_POLICY227_HPP

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include "btwstate231.hpp"

namespace MWMechanics::Btw227
{
    // Only the received server globals adapter populates this grant. Reading
    // a saved/local game global is not permission to activate the mechanic.
    struct Permission
    {
        unsigned session=0, challenge=0, spellSession=0, spellChallenge=0;
        unsigned consume=0, grant=0, nativeGrant=0, movementGrant=0, corpseGrant=0;
        unsigned livingGrant=0,clinchGrant=0,finishGrant=0,brutalGrant=0,protocol=0,generation=1;
        void invalidate()
        {
            if(++generation==0)++generation;
        }
        void reset()
        {
            const unsigned previous=generation;
            *this=Permission{};
            generation=previous;invalidate();
        }
        static bool sameName(const std::string& name,const char* lower)
        {
            std::size_t i=0;
            for(;i<name.size()&&lower[i];++i){
                const char c=name[i];
                if((c>='A'&&c<='Z'?char(c-'A'+'a'):c)!=lower[i])return false;
            }
            return i==name.size()&&lower[i]==0;
        }
        void received(const std::string& name,int value)
        {
            if(name.size()<14||name.size()>26)return;
            const unsigned v=value>0?static_cast<unsigned>(value):0;
            unsigned* member=nullptr;
            if(sameName(name,"btw_ob_session"))member=&session;
            else if(sameName(name,"btw_ob_challenge"))member=&challenge;
            else if(sameName(name,"btw_sf_oblivion"))member=&spellSession;
            else if(sameName(name,"btw_sf_oblivionchallenge"))member=&spellChallenge;
            else if(sameName(name,"btw_sf_consumeepoch"))member=&consume;
            else if(sameName(name,"btw_sf_brutalepoch225"))member=&grant;
            else if(sameName(name,"btw_sf_nativeepoch227"))member=&nativeGrant;
            else if(sameName(name,"btw_sf_moveepoch227"))member=&movementGrant;
            else if(sameName(name,"btw_sf_corpseepoch230"))member=&corpseGrant;
            else if(sameName(name,"btw_sf_livingepoch231"))member=&livingGrant;
            else if(sameName(name,"btw_sf_clinchepoch231"))member=&clinchGrant;
            else if(sameName(name,"btw_sf_finishepoch231"))member=&finishGrant;
            else if(sameName(name,"btw_sf_brutal44epoch"))member=&brutalGrant;
            else if(sameName(name,"btw_sf_protocol"))member=&protocol;
            if(!member||*member==v)return;
            // A changed established login binding cannot keep an old grant.
            if((member==&session||member==&challenge||
                member==&spellSession||member==&spellChallenge)&&*member)
                grant=consume=nativeGrant=movementGrant=corpseGrant=livingGrant=clinchGrant=finishGrant=brutalGrant=0;
            *member=v;invalidate();
        }
        bool enabled(bool logged) const
        {
            return logged&&protocol==9&&session&&challenge&&
                session==spellSession&&challenge==spellChallenge&&
                grant==consume&&nativeGrant==consume&&grant>0&&grant<=1999999999u;
        }
        bool movementEnabled(bool logged) const {return enabled(logged)&&movementGrant==consume;}
        bool corpseEnabled(bool logged) const {return enabled(logged)&&corpseGrant==consume;}
        bool livingEnabled(bool logged) const {return enabled(logged)&&livingGrant==consume;}
        bool clinchEnabled(bool logged) const {return enabled(logged)&&clinchGrant==consume;}
        bool finishEnabled(bool logged) const {return enabled(logged)&&finishGrant==consume;}
        bool brutalEnabled(bool logged) const {return enabled(logged)&&brutalGrant==consume;}
    };

    // Stage two is an independent opt-in. Only the actor owner spends
    // resources or changes movement. Observers keep ordinary TES3MP positions.
    // Double push of the existing forward analogue axis. Hysteresis prevents
    // joystick noise, a long hold or a lost-control edge becoming two taps.
    struct ForwardSprintGesture
    {
        bool down=false,active=false,blocked=false;
        float pending=0.f;
        bool step(float forward,float dt,bool allowed)
        {
            if(!std::isfinite(forward))forward=0.f;
            const bool next=forward>=(down?.35f:.85f);
            if(!allowed||!std::isfinite(dt)||dt<0.f||dt>.25f){
                down=next;active=false;pending=0.f;blocked=next;return false;
            }
            pending=std::max(0.f,pending-dt);
            if(!next){
                down=false;active=false;blocked=false;return false;
            }
            if(!down&&!blocked){
                active=pending>0.f;
                pending=active?0.f:.33f;
            }
            down=true;return active&&!blocked;
        }
        void holdUntilRelease(bool held)
        {
            *this=ForwardSprintGesture{};down=blocked=held;
        }
    };

    struct SprintState
    {
        bool pressed=false,requested=false,exhausted=false;
        void input(bool down,bool allowed)
        {
            if(!down)exhausted=false;
            pressed=down;requested=down&&allowed;
        }
    };
    struct SprintResult {float speedMultiplier=1.f,fatigueCost=0.f;};
    inline SprintResult sprint(SprintState& state,bool allowed,float duration,float current,float maximum,float encumbrance)
    {
        if(!allowed||!state.requested||state.exhausted||!(duration>0.f&&duration<=.25f)||
            !(maximum>0.f&&maximum<1.e9f)||!(current>=0.f&&current<1.e9f)||
            !(encumbrance>=0.f&&encumbrance<=1.f))return {};
        const float cost=maximum*(.04f+.02f*encumbrance)*duration;
        if(current<maximum*.12f+cost){state.exhausted=true;return {};}
        return {1.30f,cost};
    }

    struct ImpactResult {float fatigueCost=0.f;bool knockdown=false;};
    inline ImpactResult landing(bool owner,float damage,float maximumHealth,float fatigue,float maximumFatigue)
    {
        if(!owner||!(damage>0.f&&damage<1.e6f)||!(maximumHealth>0.f&&maximumHealth<1.e9f)||
            !(maximumFatigue>0.f&&maximumFatigue<1.e9f)||!(fatigue>=0.f&&fatigue<1.e9f))return {};
        const float severity=std::min(1.f,damage/maximumHealth);
        if(severity<.08f)return {};
        const float cost=std::min(fatigue,maximumFatigue*std::min(.18f,severity*.35f));
        return {cost,severity>=.20f||(severity>=.10f&&fatigue<maximumFatigue*.25f)};
    }

    struct ActorState
    {
        unsigned generation=0;
        std::uintptr_t actor=0,cell=0,weapon=0;
        bool held=false,armed=false,visual=false,guardCancel=false;
        SprintState sprintState;
        ForwardSprintGesture forwardGesture;
        PairLease pair;
        float window=0.f,counterWindow=0.f,clinchCooldown=0.f;
        int counterTarget=-1;
        void clear()
        {
            *this=ActorState{};
        }
        void bind(unsigned next,std::uintptr_t actorKey,std::uintptr_t cellKey)
        {
            if(generation!=next||actor!=actorKey||cell!=cellKey){
                // Do not turn a held input into a fresh guard on a new actor
                // identity, session, weapon or cell.
                const bool wasHeld=held;
                const bool wasSprinting=sprintState.pressed;
                const bool wasForward=forwardGesture.down;
                clear();generation=next;actor=actorKey;cell=cellKey;held=wasHeld;
                // Releasing the sprint control is required after identity change.
                sprintState.pressed=wasSprinting;sprintState.exhausted=wasSprinting;
                forwardGesture.holdUntilRelease(wasForward);
            }
        }
        void input(bool down,bool eligible,std::uintptr_t key)
        {
            if(!down){held=armed=guardCancel=false;window=0;weapon=0;return;}
            if(!held){
                held=true;armed=eligible&&key!=0;
                weapon=armed?key:0;window=armed?.45f:0.f;
            }else if(!eligible||weapon!=key){
                armed=false;window=0;weapon=0;
            }
        }
        void cancel(bool down)
        {
            clear();held=down;
        }
        void advance(float dt,bool eligible,std::uintptr_t key)
        {
            if(!std::isfinite(dt)||dt<0.f){armed=false;window=counterWindow=0.f;counterTarget=-1;return;}
            if(!eligible||weapon!=key){
                armed=false;window=0;weapon=0;
            }
            window=std::max(0.f,window-dt);
            if(window==0.f)armed=false;
            counterWindow=std::max(0.f,counterWindow-dt);
            if(counterWindow==0.f)counterTarget=-1;
            clinchCooldown=std::max(0.f,clinchCooldown-std::min(dt,.25f));
        }
        void scheduleCounter(int attacker)
        {
            if(attacker>=0&&counterWindow<=0.f){
                counterTarget=attacker;counterWindow=.85f;
            }
        }
        bool counterReady(int attacker) const
        {
            return attacker>=0&&counterTarget==attacker&&counterWindow>0.f;
        }
        bool consumeCounter(int attacker)
        {
            if(!counterReady(attacker))return false;
            counterTarget=-1;counterWindow=0;return true;
        }
        bool needsTick() const {return held||armed||visual||counterWindow>0.f||clinchCooldown>0.f||pair.active();}
    };

    struct Contact
    {
        bool permission=false,attackerLocal=false,defenderLocal=false;
        bool physicalMelee=false,eligible=false,sameCell=false;
        std::uintptr_t weapon=0;
        float facing=0.f,fatigue=0.f,maximum=0.f,damage=0.f;
    };
    struct ParryResult { bool blocked=false;float cost=0.f; };

    inline ParryResult resolve(ActorState& state,const Contact& hit)
    {
        if(!hit.permission||!hit.attackerLocal||!hit.defenderLocal||
            !hit.physicalMelee||!hit.eligible||!hit.sameCell||
            !state.held||!state.armed||state.window<=0||
            !hit.weapon||hit.weapon!=state.weapon||
            !(hit.facing>=.5f&&hit.facing<=1.0001f)||
            !(hit.damage>0.f&&hit.damage<1.e6f)||
            !(hit.maximum>0.f&&hit.maximum<1.e9f)||
            !(hit.fatigue>=0.f&&hit.fatigue<1.e9f))
            return {};
        const float cost=std::min(hit.maximum*.08f,hit.maximum*.025f+hit.damage*.12f);
        if(hit.fatigue<cost)return {};
        // This press can resolve exactly one real physical contact.
        state.armed=false;state.window=0;state.visual=true;
        return {true,cost};
    }
}
#endif
