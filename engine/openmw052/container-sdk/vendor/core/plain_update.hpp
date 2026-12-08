#pragma once
#include "container.hpp"
#include "plain_zip.hpp"
namespace app {
struct PlainResourceLayout {
    std::map<std::string,std::string> files; // canonical container path -> ZIP name
    uint64_t total=0, overhead=4096;
};
class ResourceZipInstaller {
    static void install(Container&,std::shared_ptr<ContainerStorage>,const PlainZip&,
                        const PlainResourceLayout&,const std::string&,Progress,bool,
                        const std::function<void()>&);
public:
    static PlainResourceLayout validate(const json&release,const PlainZip&,Progress={},bool verifyPayload=true);
    static uint64_t estimatedSize(const Container&,const PlainResourceLayout&);
    static void append(Container&,std::shared_ptr<ContainerStorage>privateOutput,const PlainZip&,
                       const PlainResourceLayout&,const std::string&version,Progress,
                       const std::function<void()>&checkZip);
    static void apply(Container&,std::shared_ptr<ContainerStorage>candidate,const PlainZip&,
                      const PlainResourceLayout&,const std::string&version,Progress={});
};
}
