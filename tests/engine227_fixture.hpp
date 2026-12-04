// Test-only typed substitutes for engine boundaries, not an engine implementation.
// Both production parry policy and production btwcombat227.cpp are compiled.
#pragma once
#include "btwparrypolicy227.hpp"
#include <array>
#include <cmath>
#include <string>
#include <typeinfo>

namespace ESM {
struct Weapon { enum { ShortBladeOneHand=0,AxeTwoHand=8,MarksmanBow=9 };
    struct {int mType=0;} mData; };
struct Armor {};
}
namespace osg {
struct Vec3f {
    float v[3];Vec3f(float x=0,float y=0,float z=0):v{x,y,z}{}
    float& z(){return v[2];} float length2()const{return (*this)*(*this);}
    float operator*(const Vec3f& b)const{return v[0]*b.v[0]+v[1]*b.v[1]+v[2]*b.v[2];}
    Vec3f operator-(const Vec3f& b)const{return {v[0]-b.v[0],v[1]-b.v[1],v[2]-b.v[2]};}
    void normalize(){const float l=std::sqrt(length2());if(l>0)for(auto& x:v)x/=l;}
};
struct Quat { Vec3f direction{0,1,0};Vec3f operator*(const Vec3f&)const{return direction;} };
}
namespace SceneUtil {struct PositionAttitudeTransform {osg::Quat attitude;osg::Quat getAttitude()const{return attitude;}};}
namespace MWWorld { struct CellStore{}; struct Ref; class Class; class InventoryStore;
    class Ptr {
    public:
        Ref* mRef=nullptr;CellStore* mCell=nullptr;
        Ptr()=default;Ptr(Ref* r,CellStore* c=nullptr):mRef(r),mCell(c){}
        bool isEmpty()const{return !mRef;}bool isInCell()const{return mCell!=nullptr;}
        CellStore* getCell()const{return mCell;}
        bool operator==(const Ptr& p)const{return mRef==p.mRef;}
        bool operator!=(const Ptr& p)const{return !(*this==p);}
        const Class& getClass()const;
        auto& getRefData()const;
        const std::string getTypeName()const;
        template<class T> struct Entry {T* mBase;};
        template<class T> Entry<T>* get()const;
    };
}
namespace mwmp {struct Attack{bool block=false;};}
namespace MWMechanics {
    enum DrawState_ { DrawState_Nothing,DrawState_Weapon,DrawState_Spell };
    struct DynamicStat {
        float current=100,maximum=100;
        float getCurrent()const{return current;} float getModified()const{return maximum;}
        void setCurrent(float x){current=x;}
    };
    struct AiSequence {
        MWWorld::Ptr target;bool isInCombat()const{return !target.isEmpty();}
        bool isInCombat(const MWWorld::Ptr& p)const{return !target.isEmpty()&&target==p;}
    };
    struct CreatureStats {
        enum Stance { Stance_Run, Stance_Sneak };
        Btw227::ActorState transient; DynamicStat fatigue,health;AiSequence ai;
        bool dead=false,paralysed=false,knockedDown=false,hitRecovery=false,block=false,attacking=false;
        DrawState_ drawn=DrawState_Weapon;int id=0;bool sneaking=false;
        Btw227::ActorState& btwCombat227(){return transient;}
        bool isDead()const{return dead;}bool isParalyzed()const{return paralysed;}
        bool getKnockedDown()const{return knockedDown;}bool getHitRecovery()const{return hitRecovery;}
        bool getBlock()const{return block;}void setBlock(bool b){block=b;}
        DrawState_ getDrawState()const{return drawn;}const DynamicStat& getFatigue()const{return fatigue;}
        const DynamicStat& getHealth()const{return health;} bool getStance(Stance s)const{return s==Stance_Sneak&&sneaking;}
        void setFatigue(const DynamicStat& f){fatigue=f;}int getActorId(){return id;}
        const AiSequence& getAiSequence()const{return ai;}
    };
    inline MWWorld::Ptr player;inline MWWorld::Ptr getPlayer(){return player;}
    inline unsigned wearCalls=0;
    void reduceWeaponCondition(float,bool,MWWorld::Ptr&,const MWWorld::Ptr&);
}
namespace MWWorld {
    class InventoryStore {
    public:
        enum {Slot_CarriedLeft,Slot_CarriedRight};std::array<Ptr,2> slots{};
        Ptr* getSlot(int i){return slots[i].isEmpty()?nullptr:&slots[i];}
        Ptr* end(){return nullptr;}
    };
    struct Position {osg::Vec3f pos;osg::Vec3f asVec3()const{return pos;}};
    struct RefData {int count=1;bool enabled=true;Position position;SceneUtil::PositionAttitudeTransform* base=nullptr;
        int getCount()const{return count;} bool isEnabled()const{return enabled;}
        const Position& getPosition()const{return position;}auto* getBaseNode()const{return base;}};
    enum Kind {Npc,Creature,Weapon,Armor};
    class Class {
    public:
        Kind kind=Npc;bool isActor()const{return kind==Npc||kind==Creature;}
        bool isNpc()const{return kind==Npc;}bool hasInventoryStore(const Ptr&)const{return isActor();}
        MWMechanics::CreatureStats& getCreatureStats(const Ptr&)const;
        InventoryStore& getInventoryStore(const Ptr&)const;
        int getItemHealth(const Ptr&)const;
    };
    struct Ref {Class klass;RefData data;MWMechanics::CreatureStats stats;InventoryStore inv;
        ESM::Weapon weapon;Ptr::Entry<ESM::Weapon> record{&weapon};
        bool local=true;mwmp::Attack attack;int condition=100;};
    inline const Class& Ptr::getClass()const{return mRef->klass;}
    inline auto& Ptr::getRefData()const{return mRef->data;}
    inline const std::string Ptr::getTypeName()const {
        return mRef->klass.kind==Weapon?typeid(ESM::Weapon).name():mRef->klass.kind==Armor?typeid(ESM::Armor).name():"actor";}
    template<> inline Ptr::Entry<ESM::Weapon>* Ptr::get<ESM::Weapon>()const{return &mRef->record;}
    inline MWMechanics::CreatureStats& Class::getCreatureStats(const Ptr& p)const{return p.mRef->stats;}
    inline InventoryStore& Class::getInventoryStore(const Ptr& p)const{return p.mRef->inv;}
    inline int Class::getItemHealth(const Ptr& p)const{return p.mRef->condition;}
}
namespace MWMechanics {
    inline void reduceWeaponCondition(float damage,bool hit,MWWorld::Ptr& item,const MWWorld::Ptr&){
        if(hit){++wearCalls;item.mRef->condition-=static_cast<int>(damage);}
    }
}
namespace MWBase {
    struct MechanicsManager {bool isAttackingOrSpell(const MWWorld::Ptr& p)const{return p.mRef->stats.attacking;}};
    struct Environment {MechanicsManager manager;static Environment& get(){static Environment e;return e;}
        MechanicsManager* getMechanicsManager(){return &manager;}};
}
namespace mwmp {
    struct LocalPlayer {bool logged=true;bool isLoggedIn(){return logged;}};
    struct Networking {bool connected=true;bool isConnected(){return connected;}};
    struct Main {LocalPlayer player;Networking network;
        static Main& get(){static Main m;return m;}static bool isInitialized(){return true;}
        LocalPlayer* getLocalPlayer(){return &player;}const Networking* unused()const{return &network;}
        Networking* getNetworking(){return &network;}
        LocalPlayer* getLocalPlayer()const{return const_cast<LocalPlayer*>(&player);}
        Networking* getNetworking()const{return const_cast<Networking*>(&network);}
    };
}
namespace MechanicsHelper {
    inline mwmp::Attack* getLocalAttack(const MWWorld::Ptr& p){return p.mRef->local?&p.mRef->attack:nullptr;}
    inline mwmp::Attack* getDedicatedAttack(const MWWorld::Ptr& p){return !p.mRef->local?&p.mRef->attack:nullptr;}
}
