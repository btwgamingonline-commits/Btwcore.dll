#include <components/esm/aisequence.hpp>
#include <components/esm/statstate.hpp>

namespace ESM
{
    // The packet library uses these two lifetime methods from the original
    // 0.8.1 ESM types. Their save-game readers are outside the wire library.
    template <class T>
    StatState<T>::StatState()
        : mBase(0)
        , mMod(0)
        , mCurrent(0)
        , mDamage(0)
        , mProgress(0)
    {
    }

    template StatState<int>::StatState();
    template StatState<float>::StatState();

    namespace AiSequence
    {
        AiSequence::~AiSequence()
        {
            for (const auto& entry : mPackages)
                delete entry.mPackage;
        }
    }
}
