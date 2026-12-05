/* Tests the real Bullet simulation, not a mock physics policy. */
#include "btwcorpse229.hpp"
#include "../mwmechanics/btwstate231.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
    using namespace MWPhysics::Btw229;
    void require(bool ok,const char* why)
    {
        if(!ok)throw std::runtime_error(why);
    }
    const std::vector<Triangle> floorMesh={
        {{btVector3(-4,-4,0),btVector3(4,-4,0),btVector3(4,4,0)}},
        {{btVector3(-4,-4,0),btVector3(4,4,0),btVector3(-4,4,0)}}
    };
    const std::vector<Part> body={
        {{0,0,.91},{0,0,1.12},.18,8,-1,0,0,0},
        {{0,0,1.12},{0,0,1.48},.18,11,0,.45,.45,.30},
        {{0,0,1.54},{0,0,1.73},.13,4,1,.65,.65,.50},
        {{-.22,0,1.44},{-.34,0,1.15},.065,2.4,1,1.35,1.25,.65},
        {{-.34,0,1.15},{-.36,0,.89},.055,1.5,3,1.30,.16,.28},
        {{.22,0,1.44},{.34,0,1.15},.065,2.4,1,1.35,1.25,.65},
        {{.34,0,1.15},{.36,0,.89},.055,1.5,5,1.30,.16,.28},
        {{-.12,0,.91},{-.12,0,.49},.095,5,0,1.0,.62,.40},
        {{-.12,0,.49},{-.12,0,.07},.072,3,7,1.4,.15,.22},
        {{.12,0,.91},{.12,0,.49},.095,5,0,1.0,.62,.40},
        {{.12,0,.49},{.12,0,.07},.072,3,9,1.4,.15,.22}
    };
}
int main()
{
    using namespace MWPhysics::Btw229;
    try
    {
        auto simulation=CorpseWorld::create(body,floorMesh,btVector3(0,-.28,0));
        require(bool(simulation)&&simulation->size()==11,"rig not created");
        std::vector<btVector3> parentFrames,childFrames;
        const auto initial=simulation->transform(0).getOrigin();
        for(unsigned i=1;i<body.size();++i)
        {
            parentFrames.push_back(simulation->transform(body[i].parent).inverse()*body[i].begin);
            childFrames.push_back(simulation->transform(i).inverse()*body[i].begin);
        }
        bool more=true;unsigned frames=0;
        while(more&&frames<200){more=simulation->step(btScalar(1)/60);++frames;}
        require(!more&&simulation->valid(),"collapse escaped its bounded simulation");
        require(simulation->transform(0).getOrigin().z()<initial.z()-.15,"pelvis did not collapse");
        for(unsigned i=0;i<simulation->size();++i)
        {
            const auto pose=simulation->transform(i).getOrigin();
            require(std::isfinite(pose.z())&&pose.z()>-.12,"body passed through real Bullet collision floor");
            if(i)
            {
                const auto a=simulation->transform(body[i].parent)*parentFrames[i-1];
                const auto b=simulation->transform(i)*childFrames[i-1];
                require((a-b).length()<.24,"joint separated");
            }
        }
        simulation.reset();
        std::cout<<"PASS 11 rigid bodies and 10 constraints collapse against a real triangle mesh; bounded lifetime\n";

        std::vector<std::unique_ptr<CorpseWorld>> active;
        for(unsigned i=0;i<CorpseWorld::maxActive;++i)
        {
            auto world=CorpseWorld::create(body,floorMesh,btVector3(0,0,0));
            require(bool(world),"active slot lost");active.push_back(std::move(world));
        }
        require(!CorpseWorld::available()&&!CorpseWorld::create(body,floorMesh,btVector3(0,0,0)),"active budget exceeded");
        active.pop_back();
        require(CorpseWorld::available(),"destroyed world did not release its budget");
        active.clear();
        std::cout<<"PASS bounded simultaneous physics and complete body/constraint cleanup\n";

        // The same actual Bullet budget serves the living pose. The existing
        // native get-up is not delayed by the three-second corpse lifetime.
        MWMechanics::Btw227::LivingPoseLease lease;
        lease.begin(false);
        simulation=CorpseWorld::create(body,floorMesh,btVector3(0,-.28,0));
        require(bool(simulation),"live rig not created");
        unsigned livingSteps=0;
        while(lease.step(1.f/60.f,true,true,true,true))
        {
            require(simulation->step(btScalar(1)/60)&&simulation->valid(),"living Bullet step failed");
            ++livingSteps;
        }
        require(livingSteps>40&&livingSteps<60,"living presentation exceeded its lease");
        simulation.reset();require(CorpseWorld::available(),"living recovery failed to release bodies");
        std::cout<<"PASS actual Bullet living fall and early release to native recovery\n";

        auto broken=body;broken[1].parent=2;
        require(!CorpseWorld::create(broken,floorMesh,btVector3(0,0,0)),"invalid hierarchy accepted");
        require(!CorpseWorld::create(body,{},btVector3(0,0,0)),"missing static surface accepted");
        auto invalid=floorMesh;invalid[0][1]=invalid[0][0];
        require(!CorpseWorld::create(body,invalid,btVector3(0,0,0)),"degenerate triangle accepted");
        simulation=CorpseWorld::create(body,floorMesh,btVector3(0,0,0));
        require(bool(simulation),"valid fixture failed");
        require(!simulation->step(std::numeric_limits<btScalar>::quiet_NaN())&&!simulation->valid(),"NaN timestep accepted");
        std::cout<<"PASS malformed/unsupported poses and non-finite timesteps fail closed to native presentation\n";
        return 0;
    }
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
