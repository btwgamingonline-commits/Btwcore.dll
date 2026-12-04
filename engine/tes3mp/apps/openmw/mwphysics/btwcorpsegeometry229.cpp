/* Read an immutable, local collision snapshot from the original scheduler.
 * No shape handles survive this query, no new actor collision type is added. */
#include "physicssystem.hpp"
#include "mtphysics.hpp"
#include "btwcorpse229.hpp"

#include <BulletCollision/CollisionShapes/btCompoundShape.h>
#include <BulletCollision/CollisionShapes/btConcaveShape.h>
#include <BulletCollision/CollisionShapes/btConvexShape.h>
#include <BulletCollision/CollisionShapes/btShapeHull.h>
#include <BulletCollision/CollisionShapes/btTriangleCallback.h>
#include <BulletCollision/BroadphaseCollision/btBroadphaseInterface.h>
#include <components/misc/convert.hpp>
#include <cmath>
#include <limits>

namespace MWPhysics
{
    namespace
    {
        using Surface = std::array<osg::Vec3f,3>;
        constexpr unsigned objectBudget=96,shapeBudget=256;
        bool overlaps(const btVector3& a,const btVector3& b,const btVector3& x,const btVector3& y)
        {
            return a.x()<=y.x()&&b.x()>=x.x()&&a.y()<=y.y()&&b.y()>=x.y()&&a.z()<=y.z()&&b.z()>=x.z();
        }
        bool finite(const btVector3& p)
        {
            return std::isfinite(p.x())&&std::isfinite(p.y())&&std::isfinite(p.z());
        }
        class Collector final : public btBroadphaseAabbCallback
        {
            btVector3 mOrigin,mMin,mMax;
            std::vector<Surface>& mOut;
            unsigned mObjects=0,mShapes=0;
        public:
            bool good=true;
            Collector(const btVector3& origin,btScalar radius,std::vector<Surface>& out)
                :mOrigin(origin),mMin(origin-btVector3(radius,radius,radius)),
                mMax(origin+btVector3(radius,radius,radius)),mOut(out){}

            void append(const btTransform& transform,const btVector3* local)
            {
                if(!good)return;
                btVector3 p[3]={transform*local[0],transform*local[1],transform*local[2]};
                if(!finite(p[0])||!finite(p[1])||!finite(p[2])){good=false;return;}
                btVector3 lo=p[0],hi=p[0];
                for(int i=1;i<3;++i){lo.setMin(p[i]);hi.setMax(p[i]);}
                if(!overlaps(lo,hi,mMin,mMax))return;
                if((p[1]-p[0]).cross(p[2]-p[0]).length2()<btScalar(1.e-5))return;
                if(mOut.size()>=Btw229::CorpseWorld::maxTriangles){good=false;return;}
                Surface result;
                for(int i=0;i<3;++i)result[i]=Misc::Convert::toOsg((p[i]-mOrigin)/Btw229::CorpseWorld::unitsPerMetre);
                mOut.push_back(result);
            }
            struct Triangles final : btTriangleCallback
            {
                Collector& owner;
                const btTransform transform;
                Triangles(Collector& c,const btTransform& t):owner(c),transform(t){}
                void processTriangle(btVector3* triangle,int,int) override {owner.append(transform,triangle);}
            };
            void collect(const btCollisionShape* shape,const btTransform& world)
            {
                if(!good||!shape)return;
                if(++mShapes>shapeBudget){good=false;return;}
                btVector3 lo,hi;
                shape->getAabb(world,lo,hi);
                if(!overlaps(lo,hi,mMin,mMax))return;
                if(shape->isCompound())
                {
                    const auto* compound=static_cast<const btCompoundShape*>(shape);
                    for(int i=0;i<compound->getNumChildShapes()&&good;++i)
                        collect(compound->getChildShape(i),world*compound->getChildTransform(i));
                }
                else if(shape->isConcave())
                {
                    // Convert the query AABB into this shape's local space.
                    const auto inverse=world.inverse();
                    btVector3 localMin(BT_LARGE_FLOAT,BT_LARGE_FLOAT,BT_LARGE_FLOAT),
                        localMax(-BT_LARGE_FLOAT,-BT_LARGE_FLOAT,-BT_LARGE_FLOAT);
                    for(unsigned corner=0;corner<8;++corner)
                    {
                        const btVector3 p=inverse*btVector3(corner&1?mMax.x():mMin.x(),
                            corner&2?mMax.y():mMin.y(),corner&4?mMax.z():mMin.z());
                        localMin.setMin(p);localMax.setMax(p);
                    }
                    Triangles callback(*this,world);
                    static_cast<const btConcaveShape*>(shape)->processAllTriangles(&callback,localMin,localMax);
                }
                else if(shape->isConvex())
                {
                    const auto* convex=static_cast<const btConvexShape*>(shape);
                    btShapeHull hull(convex);
                    if(!hull.buildHull(convex->getMargin())){good=false;return;}
                    const auto* indices=hull.getIndexPointer();
                    const auto* vertices=hull.getVertexPointer();
                    for(unsigned i=0;i<static_cast<unsigned>(hull.numIndices())&&good;i+=3)
                    {
                        const btVector3 t[3]={vertices[indices[i]],vertices[indices[i+1]],vertices[indices[i+2]]};
                        append(world,t);
                    }
                }
                else good=false; // unsupported nearby collision: use normal death
            }
            bool process(const btBroadphaseProxy* proxy) override
            {
                if(!good)return false;
                if(!(proxy->m_collisionFilterGroup&(CollisionType_World|CollisionType_Door|CollisionType_HeightMap)))
                    return true;
                if(++mObjects>objectBudget){good=false;return false;}
                const auto* object=static_cast<const btCollisionObject*>(proxy->m_clientObject);
                if(object&&object->getCollisionShape()&&object->hasContactResponse())
                    collect(object->getCollisionShape(),object->getWorldTransform());
                return good;
            }
        };
    }

    bool PhysicsSystem::corpseSurfaceSnapshot(const osg::Vec3f& origin,float radius,
        std::vector<std::array<osg::Vec3f,3>>& triangles) const
    {
        triangles.clear();
        if(!(radius>=64.f&&radius<=256.f))return false;
        const auto center=Misc::Convert::toBullet(origin);
        if(!finite(center))return false;
        const btVector3 delta(radius,radius,radius);
        Collector collect(center,radius,triangles);
        // The existing scheduler holds its shared collision-world lock.
        // Mesh data is copied while valid; the cosmetic world owns the copy.
        mTaskScheduler->aabbTest(center-delta,center+delta,collect);
        if(!collect.good||triangles.empty()){triangles.clear();return false;}
        return true;
    }
}
