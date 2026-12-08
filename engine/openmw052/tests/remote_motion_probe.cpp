#include "../host/remote_motion.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
    using BTW::NetSync::Motion;
    using BTW::NetSync::Snapshot;

    void require(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    void checkBufferedMovement()
    {
        Motion motion;
        Snapshot pose;
        pose.direction[1] = 1.f;
        for (std::uint64_t time = 1000; time <= 1600; time += 10)
        {
            if ((time - 1000) % 50 == 0)
                pose.position[0] = static_cast<float>(time - 1000) * .4f;
            require(motion.frame(pose, .01f, time, false), "A finite remote pose was rejected");
            require(motion.position()[0] <= pose.position[0], "The visible position overshot the network position");
        }
        require(motion.sampleCount() == 13, "Render frames created duplicate network snapshots");
        require(motion.position()[0] > 170.f && motion.position()[0] < 235.f,
            "The presentation timeline failed to follow the buffer");

        const auto first = motion.position()[0];
        require(motion.frame(pose, .01f, 1610, false), "Presentation stopped between network packets");
        require(motion.position()[0] > first, "The model froze between network packets");
        for (std::uint64_t time = 1620; time <= 2600; time += 10)
            require(motion.frame(pose, .01f, time, false), "Presentation failed during packet loss");
        require(motion.position()[0] <= pose.position[0] + 80.1f, "Prediction exceeded its distance limit");
        require(motion.playhead() <= 1600 + Motion::PredictionMs, "Prediction consumed time during an outage");
        require(std::abs(motion.velocity()[0]) < .12f, "A stalled connection kept moving the model");

        pose.direction = {};
        require(motion.frame(pose, .01f, 2610, false), "The stop update was lost");
        for (std::uint64_t time = 2620; time <= 3700; time += 10)
            motion.frame(pose, .01f, time, false);
        require(std::abs(motion.position()[0] - pose.position[0]) < .06f, "The visible model did not settle on the stop");
    }

    void checkResetsAndRotation()
    {
        Motion motion;
        Snapshot pose;
        require(motion.frame(pose, .016f, 1000, false), "Initial pose failed");
        const auto first = motion.rotation({ 0.0, 0.0, .99996, .00873 });
        require(motion.frame(pose, .016f, 1016, false), "Second pose failed");
        const auto turned = motion.rotation({ 0.0, 0.0, -.99996, .00873 });
        require(first[2] * turned[2] > .99, "Yaw used the long path around the half turn");
        require(motion.rotation({ 0.0, 0.0, 1.0, 0.0 }) == turned, "Rotation advanced twice in a frame");

        pose.position[0] = 900.f;
        require(motion.frame(pose, .016f, 1032, false) && motion.position() == pose.position,
            "A teleport was interpolated");
        pose.position[0] += 5.f;
        require(motion.frame(pose, .016f, 1048, true) && motion.position() == pose.position
                && motion.sampleCount() == 1,
            "A cell or model reset kept snapshots from the previous scene");
        require(!motion.acceptsNativePosition({ 0.f, 0.f, 0.f }) && !motion.ready(),
            "A stale scene transform entered the presentation timeline");

        pose.rotation[2] = std::numeric_limits<float>::quiet_NaN();
        require(!motion.frame(pose, .016f, 1064, false) && !motion.ready(), "An invalid packet entered the timeline");
    }
}

int main()
{
    try
    {
        checkBufferedMovement();
        checkResetsAndRotation();
        std::cout << "BTW remote presentation passed movement, packet loss, stop, yaw and reset checks\n";
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
