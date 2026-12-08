#pragma once
#include "common.hpp"
namespace app {
class ContainerStorage {
public:
    virtual ~ContainerStorage()=default;
    virtual uint64_t size()const=0;
    virtual Bytes read(uint64_t,size_t)const=0;
    virtual void appendState(uint64_t observed,uint64_t end,const Bytes&,const Bytes&)=0;
    virtual fs::path pathHint()const=0;
    virtual std::pair<uint64_t,uint64_t> identity()const=0;
    virtual void write(uint64_t,const Bytes&)=0;
    virtual void truncate(uint64_t)=0;
    virtual void sync()=0;
    virtual bool regular()const=0;
    virtual uint64_t availableBytes()const=0;
    // Only for a separately opened, app-private regular-file descriptor.
    virtual void lockPrivateAppend()=0;
    virtual void unlockPrivateAppend()noexcept=0;
};
std::shared_ptr<ContainerStorage>openContainerPath(const fs::path&,bool);
std::shared_ptr<ContainerStorage>duplicateContainerFd(int,bool);
// Independent positional I/O implementation for a provider that returns
// inconsistent bytes from pread. Retains the exact authorized descriptor.
std::shared_ptr<ContainerStorage>duplicateContainerFdSeekRead(int);
Bytes readBoundedFd(int,uint64_t);
std::unique_ptr<std::ostream> containerOutputStream(std::shared_ptr<ContainerStorage>);
}
