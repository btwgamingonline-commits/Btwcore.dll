#pragma once
#include "plain_zip.hpp"
#include "resource_update.hpp"
namespace app {
// Preserve installed directory/file spelling while rejecting mapped Unicode
// aliases. ZIP wrapper removal must happen before collision detection.
class ResourcePaths {
    struct Node { std::string path; bool directory,ambiguous=false; };
    std::map<std::string,Node> nodes_;
    void baseNode(const std::string &path,bool directory) {
        auto key=plainZipCollisionKey(path);auto inserted=nodes_.emplace(key,Node{path,directory});
        if(!inserted.second) {
            auto &previous=inserted.first->second;
            if(previous.directory!=directory || (!directory && previous.path!=path)
                    || !plainZipPathCaseEquivalent(previous.path,path)) previous.ambiguous=true;
        }
    }
public:
    void base(const std::string &raw) {
        const auto path=safe(raw);
        for(auto slash=path.find('/');slash!=std::string::npos;slash=path.find('/',slash+1))baseNode(path.substr(0,slash),true);
        baseNode(path,false);
    }
    std::string destination(const std::string &raw) {
        auto path=safe(raw);std::string current;size_t at=0;
        for(;;) {
            auto slash=path.find('/',at);const bool last=slash==std::string::npos;
            const auto leaf=path.substr(at,last?path.size()-at:slash-at);
            auto next=current.empty()?leaf:current+"/"+leaf;auto key=plainZipCollisionKey(next);
            auto found=nodes_.find(key);
            if(found!=nodes_.end()) {
                require(!found->second.ambiguous,"Ambiguous resource path spelling: "+next);
                require(plainZipPathCaseEquivalent(next,found->second.path),"Conservative Unicode resource alias: "+next);
                require(found->second.directory!=last,"Resource file/directory conflict: "+next);
                next=found->second.path;
            } else nodes_.emplace(key,Node{next,!last});
            if(last)return next;
            current=std::move(next);at=slash+1;
        }
    }
};
}
