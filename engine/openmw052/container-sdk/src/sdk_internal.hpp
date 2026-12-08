#pragma once
#include "btw_container.h"
#include "container.hpp"
#include "directory_index.hpp"
#include <atomic>
#include <mutex>
struct btw_container {
    std::atomic<size_t>references{1};
    std::atomic<bool>updating{false};
    std::mutex mutex;
    std::shared_ptr<app::ContainerStorage>storage;
    app::SessionSecrets::Ptr credentials;
    const app::json &boot;
    std::unique_ptr<app::Container>reader;
    app::DirectoryIndex index;
    std::set<std::string>files;
    bool writable;
    app::json coreSettingsCache;
    btw_container(std::shared_ptr<app::ContainerStorage>s,app::SessionSecrets::Ptr material,bool writing)
        :storage(std::move(s)),credentials(std::move(material)),boot(credentials->config()),reader(new app::Container(storage,credentials)),writable(writing){
        index.directory("");for(auto name:{"config","config/saves","config/cache","config/screenshots"})index.directory(name);
        for(const auto&name:reader->names()){files.insert(name);index.file(name);}
    }
};
namespace btw_sdk {
void setError(const std::string&)noexcept;
bool beginUpdate(btw_container*);
void endUpdate(btw_container*)noexcept;
bool updateMatches(btw_update_plan*,btw_container*)noexcept;
int appendUpdateToFd(btw_update_plan*,int zipFd,int privateFd,btw_update_progress,void*)noexcept;
}
