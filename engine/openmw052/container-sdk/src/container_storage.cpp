#include "container_storage.hpp"
#include <cerrno>
#include <climits>
#include <cstring>
#include <fcntl.h>
#include <mutex>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
namespace app { namespace {
static_assert(sizeof(off_t)>=8,"64-bit file offsets required");
std::runtime_error ioError(const char *op){return std::runtime_error(std::string(op)+": "+std::strerror(errno));}
struct Fd {
    int value;
    explicit Fd(int v):value(v){}
    Fd(Fd&&v)noexcept:value(v.value){v.value=-1;}
    Fd(const Fd&)=delete;
    ~Fd(){if(value>=0)::close(value);}
};
uint64_t sizeOf(int fd){struct stat s{};if(::fstat(fd,&s))throw ioError("Cannot stat encrypted descriptor");require(s.st_size>=0,"Negative file size");return uint64_t(s.st_size);}
Bytes readAt(int fd,uint64_t offset,size_t count){
    require(offset<=uint64_t(INT64_MAX)&&count<=uint64_t(INT64_MAX)-offset,"Encrypted offset overflow");
    Bytes out(count);size_t done=0;
    while(done<count){auto n=::pread(fd,out.data()+done,std::min<size_t>(count-done,1024*1024),off_t(offset+done));
        if(n<0&&errno==EINTR)continue;if(n<0)throw ioError("Cannot read encrypted descriptor");require(n!=0,"Truncated encrypted descriptor");done+=size_t(n);}
    return out;
}
Bytes seekReadAt(int fd,uint64_t offset,size_t count){
    require(offset<=uint64_t(INT64_MAX)&&count<=uint64_t(INT64_MAX)-offset,"Encrypted offset overflow");
    const auto previous=::lseek(fd,0,SEEK_CUR);
    if(previous<0)throw ioError("Cannot get descriptor position");
    struct Restore{int fd;off_t position;~Restore(){(void)::lseek(fd,position,SEEK_SET);}} restore{fd,previous};
    if(::lseek(fd,off_t(offset),SEEK_SET)!=off_t(offset))throw ioError("Cannot seek encrypted descriptor");
    Bytes out(count);size_t done=0;
    while(done<count){auto n=::read(fd,out.data()+done,std::min<size_t>(count-done,1024*1024));
        if(n<0&&errno==EINTR)continue;if(n<0)throw ioError("Cannot read encrypted descriptor after seek");
        require(n!=0,"Truncated encrypted descriptor after seek");done+=size_t(n);}
    return out;
}
void writeAt(int fd,uint64_t offset,const Bytes&data){
    require(offset<=uint64_t(INT64_MAX)&&data.size()<=uint64_t(INT64_MAX)-offset,"State offset overflow");size_t done=0;
    while(done<data.size()){auto n=::pwrite(fd,data.data()+done,std::min<size_t>(data.size()-done,1024*1024),off_t(offset+done));
        if(n<0&&errno==EINTR)continue;if(n<0)throw ioError("Cannot persist encrypted state");require(n!=0,"State write made no progress");done+=size_t(n);}
}
class PosixStorage final:public ContainerStorage {
    Fd fd_;bool writable_;fs::path hint_;bool seekRead_;mutable std::mutex positionLock_;
public:
    PosixStorage(Fd fd,bool writable,fs::path hint,bool seekRead=false):fd_(std::move(fd)),writable_(writable),hint_(std::move(hint)),seekRead_(seekRead){
        require(fd_.value>=0,"Invalid descriptor");if(::lseek(fd_.value,0,SEEK_CUR)<0)throw ioError("Seekable encrypted file required");
        auto flags=::fcntl(fd_.value,F_GETFL);if(flags<0)throw ioError("Cannot inspect descriptor");require((flags&O_ACCMODE)!=O_WRONLY,"Readable descriptor required");
        if(writable_){require((flags&O_ACCMODE)==O_RDWR,"Read/write descriptor required");require(!(flags&O_APPEND),"Append-mode descriptor unsupported");}(void)size();
    }
    uint64_t size()const override{return sizeOf(fd_.value);}
    Bytes read(uint64_t offset,size_t count)const override{
        if(!seekRead_)return readAt(fd_.value,offset,count);
        std::lock_guard<std::mutex> lock(positionLock_);return seekReadAt(fd_.value,offset,count);
    }
    fs::path pathHint()const override{return hint_;}
    std::pair<uint64_t,uint64_t>identity()const override{
        struct stat s{};if(::fstat(fd_.value,&s))throw ioError("Cannot identify descriptor");return {uint64_t(s.st_dev),uint64_t(s.st_ino)};
    }
    void write(uint64_t offset,const Bytes&data)override{require(writable_,"Descriptor is read-only");writeAt(fd_.value,offset,data);}
    void truncate(uint64_t length)override{require(writable_&&length<=uint64_t(INT64_MAX),"Invalid descriptor truncate");if(::ftruncate(fd_.value,off_t(length)))throw ioError("Cannot resize candidate");}
    void sync()override{if(::fsync(fd_.value))throw ioError("Cannot sync candidate");}
    bool regular()const override{struct stat s{};if(::fstat(fd_.value,&s))throw ioError("Cannot stat candidate");return S_ISREG(s.st_mode);}
    uint64_t availableBytes()const override{
        struct statvfs s{};if(::fstatvfs(fd_.value,&s)||!s.f_frsize)return UINT64_MAX;
        if(uint64_t(s.f_bavail)>UINT64_MAX/uint64_t(s.f_frsize))return UINT64_MAX;
        return uint64_t(s.f_bavail)*uint64_t(s.f_frsize);
    }
    void lockPrivateAppend()override{
        struct stat s{};if(::fstat(fd_.value,&s))throw ioError("Cannot stat private container");
        require(writable_&&S_ISREG(s.st_mode)&&s.st_uid==::geteuid()
                &&s.st_nlink==1&&!(s.st_mode&0022),"Direct append requires an app-owned regular file");
        if(::flock(fd_.value,LOCK_EX|LOCK_NB))throw ioError("Cannot lock private container for update");
    }
    void unlockPrivateAppend()noexcept override{::flock(fd_.value,LOCK_UN);}
    void appendState(uint64_t observed,uint64_t end,const Bytes&head,const Bytes&cipher)override{
        require(writable_,"Encrypted container read-only");if(::flock(fd_.value,LOCK_EX|LOCK_NB))throw ioError("Cannot lock encrypted journal");
        struct Unlock{int fd;~Unlock(){::flock(fd,LOCK_UN);}}unlock{fd_.value};
        require(size()==observed,"Container changed in another process; reopen before saving");require(end<=observed&&end<=uint64_t(INT64_MAX),"Invalid journal boundary");
        if(end!=observed&&::ftruncate(fd_.value,off_t(end)))throw ioError("Cannot trim incomplete journal tail");
        writeAt(fd_.value,end,head);writeAt(fd_.value,end+head.size(),cipher);if(::fsync(fd_.value))throw ioError("Cannot sync encrypted journal");
    }
};
class OutputBuffer final:public std::streambuf {
    std::shared_ptr<ContainerStorage>storage_;uint64_t position_=0;
    std::streamsize xsputn(const char*data,std::streamsize count)override{
        if(count<=0)return 0;Bytes bytes(reinterpret_cast<const unsigned char*>(data),reinterpret_cast<const unsigned char*>(data)+size_t(count));
        storage_->write(position_,bytes);position_+=uint64_t(count);return count;
    }
    int_type overflow(int_type c)override{if(traits_type::eq_int_type(c,traits_type::eof()))return traits_type::not_eof(c);char b=traits_type::to_char_type(c);xsputn(&b,1);return c;}
    int sync()override{storage_->sync();return 0;}
public:explicit OutputBuffer(std::shared_ptr<ContainerStorage>s):storage_(std::move(s)){}
};
class OutputStream final:public std::ostream{
    OutputBuffer buffer_;
public:explicit OutputStream(std::shared_ptr<ContainerStorage>s):std::ostream(nullptr),buffer_(std::move(s)){rdbuf(&buffer_);exceptions(std::ios::badbit|std::ios::failbit);}
};
}
std::shared_ptr<ContainerStorage>openContainerPath(const fs::path&path,bool writable){auto fd=::open(path.c_str(),(writable?O_RDWR:O_RDONLY)|O_CLOEXEC);if(fd<0)throw ioError("Cannot open encrypted container");return std::make_shared<PosixStorage>(Fd(fd),writable,path);}
std::shared_ptr<ContainerStorage>duplicateContainerFd(int fd,bool writable){auto copy=::fcntl(fd,F_DUPFD_CLOEXEC,0);if(copy<0)throw ioError("Cannot retain encrypted descriptor");return std::make_shared<PosixStorage>(Fd(copy),writable,fs::path());}
std::shared_ptr<ContainerStorage>duplicateContainerFdSeekRead(int fd){auto copy=::fcntl(fd,F_DUPFD_CLOEXEC,0);if(copy<0)throw ioError("Cannot retain encrypted descriptor");return std::make_shared<PosixStorage>(Fd(copy),false,fs::path(),true);}
Bytes readBoundedFd(int fd,uint64_t maximum){auto size=sizeOf(fd);require(size<=maximum&&size<=SIZE_MAX,"Prepared EXE exceeds 64 MiB capsule limit");return readAt(fd,0,size_t(size));}
std::unique_ptr<std::ostream>containerOutputStream(std::shared_ptr<ContainerStorage>s){return std::unique_ptr<std::ostream>(new OutputStream(std::move(s)));}
}
