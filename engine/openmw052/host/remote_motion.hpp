// The BTW 216 presentation timeline, expressed only in portable numerical
// state. All timestamps are local observations; TES3MP 0.8.1 packets have no
// sender sequence/time here. Never feed the displayed pose back into RefData,
// movement input, physics, gameplay, or outgoing packets.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace BTW { namespace NetSync {

using Vec = std::array<float, 3>;
using Quaternion = std::array<double, 4>;

inline bool sane(const Vec& value)
{
    return std::all_of(value.begin(), value.end(), [](float x) {
        return std::isfinite(x) && x > -10000000.f && x < 10000000.f;
    });
}

inline Vec difference(const Vec& a, const Vec& b)
{
    return {a[0]-b[0], a[1]-b[1], a[2]-b[2]};
}

inline float lengthSquared(const Vec& v)
{
    return v[0]*v[0] + v[1]*v[1] + v[2]*v[2];
}

inline float length(const Vec& v)
{
    return std::sqrt(lengthSquared(v));
}

inline void limit(Vec& v, float maximum)
{
    const float squared = lengthSquared(v);
    if (squared <= maximum*maximum)
        return;
    const float scale = maximum / std::sqrt(squared);
    for (float& x : v)
        x *= scale;
}

struct Snapshot
{
    Vec position{}, rotation{}, direction{}, directionRotation{};
    bool sane() const
    {
        return NetSync::sane(position) && NetSync::sane(rotation)
            && NetSync::sane(direction) && NetSync::sane(directionRotation);
    }
    bool moving() const
    {
        return std::max({std::abs(direction[0]), std::abs(direction[1]), std::abs(direction[2])}) >= .001f;
    }
};

inline bool changed(const Snapshot& oldPose, const Snapshot& newPose)
{
    for (unsigned i=0; i<3; ++i)
        if (std::abs(newPose.position[i]-oldPose.position[i]) > .0001f
            || std::abs(std::remainder(newPose.rotation[i]-oldPose.rotation[i], 6.28318530718f)) > .00001f
            || std::abs(newPose.direction[i]-oldPose.direction[i]) > .00001f
            || std::abs(newPose.directionRotation[i]-oldPose.directionRotation[i]) > .00001f)
            return true;
    return false;
}

struct Sample
{
    std::uint64_t time = 0;
    Vec position{};
    bool moving = false;
};

struct Target
{
    Vec position{}, velocity{};
};

class Motion
{
public:
    static constexpr unsigned Capacity = 32;
    static constexpr unsigned GapWindow = 6;
    static constexpr std::uint64_t PredictionMs = 120;
    static constexpr float TeleportDistance = 600.f;
    static constexpr float MaxVelocity = 5000.f;

    void invalidate() { mReady = false; mRotationReady = false; mRotationAdvanced = false; }

    bool ready() const { return mReady; }
    const Vec& position() const { return mPresented; }
    const Vec& velocity() const { return mVelocity; }
    unsigned sampleCount() const { return mCount; }
    double playhead() const { return mPlayheadMs; }
    std::uint64_t lastFrame() const { return mFrameMs; }

    bool frame(const Snapshot& pose, float dt, std::uint64_t now, bool reset)
    {
        if (!pose.sane() || !std::isfinite(dt) || dt <= 0.f || dt > .25f)
        {
            invalidate();
            return false;
        }
        if (reset || !mReady || now < mFrameMs || now-mFrameMs > 250)
            hardReset(pose, now);
        else if (changed(mRaw, pose))
            observe(pose, now);
        mFrameMs = now;
        mFrameDt = dt;
        mRotationAdvanced = false;

        const unsigned steps = static_cast<unsigned>(dt/.05f)+1;
        const float step = dt/static_cast<float>(steps);
        for (unsigned i=0; i<steps; ++i)
        {
            const double t=static_cast<double>(now) - (steps-1-i)*static_cast<double>(step)*1000.;
            present(target(step,t), step);
        }
        return true;
    }

    bool acceptsNativePosition(const Vec& native)
    {
        if (!ready() || !sane(native))
            return false;
        if (lengthSquared(difference(native, mPresented)) > TeleportDistance*TeleportDistance)
        {
            invalidate();
            return false;
        }
        return true;
    }

    Quaternion rotation(Quaternion native)
    {
        double norm = 0.;
        for (const auto component : native)
        {
            if (!std::isfinite(component) || std::abs(component)>10000000.)
                return native;
            norm += component*component;
        }
        if (!ready() || norm < 1e-12 || norm > 1e12)
            return native;

        const double inverse = 1./std::sqrt(norm);
        for (double& component : native)
            component *= inverse;
        if (!mRotationReady)
        {
            mRotation = native;
            mRotationReady = true;
        }
        else if (!mRotationAdvanced)
        {
            double dot = 0.;
            for (unsigned i=0; i<4; ++i)
                dot += native[i]*mRotation[i];
            if (dot < 0.)
                for (double& component : native)
                    component = -component;
            // Same shortest-arc, per-frame time response as Windows 216.
            const double alpha = 1.-std::exp(-static_cast<double>(mFrameDt)*1000./170.);
            norm = 0.;
            for (unsigned i=0; i<4; ++i)
            {
                mRotation[i] += (native[i]-mRotation[i])*alpha;
                norm += mRotation[i]*mRotation[i];
            }
            if (!std::isfinite(norm) || norm < 1e-12)
                mRotation = native;
            else
            {
                const double inverseRotation = 1./std::sqrt(norm);
                for (double& component : mRotation)
                    component *= inverseRotation;
            }
        }
        mRotationAdvanced = true;
        return mRotation;
    }

private:
    bool mReady=false, mRotationReady=false, mRotationAdvanced=false, mPlayheadReady=false;
    std::array<Sample,Capacity> mTimeline{};
    unsigned mHead=0, mCount=0, mGapHead=0, mGapCount=0;
    std::array<float,GapWindow> mGapHistory{};
    float mAverageGap=16.67f, mJitter=0.f;
    double mPlayheadMs=0.;
    std::uint64_t mFrameMs=0, mLastSnapshot=0;
    float mFrameDt=0.f;
    Snapshot mRaw{};
    Vec mPresented{}, mVelocity{}, mGuide{};
    Quaternion mRotation{};

    const Sample& at(unsigned i) const
    {
        return mTimeline[(mHead+Capacity-mCount+i)%Capacity];
    }

    void push(const Snapshot& pose, std::uint64_t now)
    {
        unsigned index = mHead;
        if (mCount && at(mCount-1).time == now)
            index = (mHead+Capacity-1)%Capacity;
        else
        {
            mHead = (mHead+1)%Capacity;
            if (mCount < Capacity)
                ++mCount;
        }
        mTimeline[index] = {now, pose.position, pose.moving()};
        mRaw = pose;
        mLastSnapshot = now;
    }

    void reseed(const Snapshot& pose, std::uint64_t now)
    {
        mCount=mHead=mGapCount=mGapHead=0;
        mPlayheadReady=false;
        mAverageGap=16.67f;
        mJitter=0.f;
        push(pose,now);
    }

    void hardReset(const Snapshot& pose, std::uint64_t now)
    {
        reseed(pose,now);
        mPresented=pose.position;
        mVelocity={};
        mGuide={};
        mReady=true;
        mRotationReady=false;
        mRotationAdvanced=false;
    }

    void observe(const Snapshot& pose, std::uint64_t now)
    {
        if (now < mLastSnapshot || length(difference(pose.position,mRaw.position)) > TeleportDistance)
        {
            hardReset(pose,now);
            return;
        }
        const auto gap=now-mLastSnapshot;
        const float pauseMs=std::clamp(4.f*mAverageGap+2.f*mJitter,250.f,600.f);
        if (static_cast<double>(gap) > pauseMs)
            reseed(pose,now);
        else
        {
            if (gap)
            {
                mGapHistory[mGapHead]=static_cast<float>(gap);
                mGapHead=(mGapHead+1)%GapWindow;
                if (mGapCount<GapWindow) ++mGapCount;
                float sum=0.f, mad=0.f;
                for (unsigned i=0; i<mGapCount; ++i) sum+=mGapHistory[i];
                mAverageGap=sum/mGapCount;
                for (unsigned i=0; i<mGapCount; ++i) mad+=std::abs(mGapHistory[i]-mAverageGap);
                const float measured=mad/mGapCount;
                if (measured>=mJitter) mJitter=measured;
                else mJitter+=(measured-mJitter)*gap/(500.f+gap);
            }
            push(pose,now);
        }
    }

    static Vec segmentVelocity(const Sample& a, const Sample& b)
    {
        if (b.time<=a.time)
            return {};
        Vec velocity = difference(b.position,a.position);
        const float rate=1000.f/static_cast<float>(b.time-a.time);
        for (auto& v : velocity)
            v*=rate;
        limit(velocity,MaxVelocity);
        return velocity;
    }

    Target target(float dt, double now)
    {
        const Sample& latest = at(mCount-1);
        const Sample& oldest = at(0);
        const float delay=std::clamp(1.25f*mAverageGap+1.6f*mJitter,50.f,220.f);
        const double desired=now-delay;
        double cursor=desired;
        if (mPlayheadReady)
        {
            const double step=dt*1000.;
            const float rate=std::clamp(1.f+static_cast<float>((desired-(mPlayheadMs+step))/500.),.85f,1.15f);
            cursor=mPlayheadMs+step*rate;
        }
        cursor=std::min(cursor,std::min(now,static_cast<double>(latest.time)+PredictionMs));
        if (mPlayheadReady) cursor=std::max(cursor,mPlayheadMs);
        mPlayheadReady=true;
        mPlayheadMs=cursor;

        if(cursor<=static_cast<double>(oldest.time))
            return {oldest.position,{}};
        if(cursor>static_cast<double>(latest.time))
        {
            Target result{latest.position,{}};
            if (mCount<2 || !latest.moving)
                return result;
            const Sample& previous=at(mCount-2);
            Vec motion=segmentVelocity(at(mCount>4?mCount-4:0),latest);
            const Vec lastMovement=difference(latest.position,previous.position);
            float dot=0.f;
            for(unsigned i=0;i<3;++i) dot+=motion[i]*lastMovement[i];
            if(dot<=0.f) motion=segmentVelocity(previous,latest);
            constexpr float horizon=PredictionMs*.001f;
            // At most 80 units and 120 ms of damped, visual-only prediction.
            limit(motion,80.f/(horizon*.5f));
            const float age=std::clamp(static_cast<float>((cursor-latest.time)*.001),0.f,horizon);
            const float remaining=1.f-age/horizon;
            const float travel=age*(1.f+remaining)*.5f;
            for(unsigned i=0;i<3;++i)
            {
                result.position[i]+=motion[i]*travel;
                result.velocity[i]=motion[i]*remaining;
            }
            return result;
        }

        unsigned left=0,right=mCount-1;
        while(right-left>1)
        {
            const unsigned mid=(left+right)/2;
            if(cursor>static_cast<double>(at(mid).time)) left=mid;
            else right=mid;
        }
        const Sample& a=at(left); const Sample& b=at(right);
        if (b.time<=a.time)
            return {b.position,{}};
        const float alpha=static_cast<float>((cursor-a.time)/(b.time-a.time));
        Target result{a.position,segmentVelocity(a,b)};
        for(unsigned i=0;i<3;++i)
            result.position[i]+=alpha*(b.position[i]-a.position[i]);
        return result;
    }

    void present(const Target& sample, float dt)
    {
        constexpr float restSpeed=.12f, restDistance=.05f;
        const bool stationary=length(sample.velocity)<restSpeed;
        const float jitter=stationary?0.f:std::clamp(mJitter,0.f,40.f);
        const float guideSec=(38.f+10.f*jitter)*.001f;
        const float catchupSec=(90.f+8.f*jitter)*.001f;
        const float guideGain=dt/(dt+guideSec);
        const Vec error=difference(sample.position,mPresented);
        Vec correction{};
        for(unsigned i=0;i<3;++i)
        {
            mGuide[i]+=(sample.velocity[i]-mGuide[i])*guideGain;
            correction[i]=(error[i]-.5f*dt*mGuide[i])/catchupSec;
        }
        const float distance=length(error);
        const float guideSpeed=length(mGuide);
        if(stationary&&distance<=restDistance&&guideSpeed<=restSpeed)
        {
            mPresented=sample.position;
            mVelocity={};
            return;
        }
        limit(correction,120.f+guideSpeed*.5f);
        Vec desired{};
        for(unsigned i=0;i<3;++i) desired[i]=mGuide[i]+correction[i];
        limit(desired,MaxVelocity);
        const float acceleration=length(desired)<length(mVelocity)?5200.f:4200.f;
        Vec delta=difference(desired,mVelocity);
        limit(delta,acceleration*dt);

        Vec step{};
        float toward=0.f;
        for(unsigned i=0;i<3;++i)
        {
            step[i]=(mVelocity[i]+.5f*delta[i])*dt;
            toward+=step[i]*error[i];
        }
        if(stationary&&distance>0.f&&toward>=distance*distance)
        {
            mPresented=sample.position;
            mVelocity={};
            return;
        }
        for(unsigned i=0;i<3;++i)
        {
            mVelocity[i]+=delta[i];
            mPresented[i]+=step[i];
        }
    }
};

}}
