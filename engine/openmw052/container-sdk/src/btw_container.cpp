#include "btw_container.h"
#include "container.hpp"
#include "directory_index.hpp"
#include "secret_memory.hpp"
#include "sdk_internal.hpp"
#include "core_settings.hpp"
#include <atomic>
#include <cstring>
#include <mutex>
namespace {
thread_local std::string lastError;std::mutex activeMutex;btw_container*active=nullptr;btw_container*updatingContext=nullptr;
void error(const std::string&message)noexcept{try{lastError=message;}catch(...){}}
template<class F>int guarded(F f)noexcept{lastError.clear();try{return f();}catch(const std::exception&e){error(e.what());}catch(...){error("Unknown encrypted container error");}return BTW_ERROR;}
int invalid(const char*message){error(message);return BTW_INVALID_ARGUMENT;}
std::string logical(const char*raw,bool rootAllowed=false){app::require(raw,"Logical path required");auto n=::strnlen(raw,4097);app::require(n<=4096,"Logical path exceeds 4096 bytes");if(!n&&rootAllowed)return{};return app::lower(app::safe(std::string(raw,n)));}
int missing(const std::string&name){error("Container entry not found: "+name);return BTW_NOT_FOUND;}
bool statLocked(btw_container&c,const std::string&path,btw_file_info&info){
    if(!path.empty()&&c.reader->exists(path)){info={c.reader->size(path),BTW_FILE,uint32_t(c.writable&&app::mutablePath(path))};return true;}
    if(c.index.containsDirectory(path)&&c.reader->directory(path)){info={0,BTW_DIRECTORY,uint32_t(c.writable&&(path=="config"||path.rfind("config/",0)==0))};return true;}return false;
}
int makeContext(std::shared_ptr<app::ContainerStorage>storage,std::optional<app::json>boot,bool writable,btw_container**result,int retryFd=-1){
    app::json empty;app::SecretJsonScope wipeBoot(boot?*boot:empty);
    app::require(boot&&boot->value("container",std::string())=="BTWPCK03","Select paired prepared BTW.exe for encrypted BTWPCK03 (0.6.0 or later)");
    (*boot)["androidResourcesOnly"]=true;
    auto material=app::SessionSecrets::consume(std::move(*boot));
    try {std::unique_ptr<btw_container>c(new btw_container(storage,material,writable));*result=c.release();return BTW_OK;}
    catch(const std::exception&first){
        std::string message=first.what();
        if(retryFd<0||(message.find("[journal-layout]")==std::string::npos&&message.find("[state-journal]")==std::string::npos&&message.find("[resource-commit]")==std::string::npos))throw;
        // Retry the SAME source using seek/read, with the original verification
        // criteria and read-only access. Never skip a record or weaken GCM.
        try {auto alternate=app::duplicateContainerFdSeekRead(retryFd);
            app::require(alternate->identity()==storage->identity()&&alternate->size()==storage->size(),"Descriptor changed during read retry");
            std::unique_ptr<btw_container>c(new btw_container(alternate,material,false));
            *result=c.release();return BTW_OK;
        } catch(const std::exception& second){
            throw std::runtime_error(message+(message==second.what()?" readRetry=seek-read-same-error":" readRetry=seek-read-different-error"));
        }
    }
}
using Entry=std::pair<std::string,btw_file_info>;
int emit(std::vector<Entry>entries,btw_entry_callback callback,void*user){for(const auto&e:entries)if(callback(user,e.first.c_str(),&e.second)){error("Enumeration cancelled");return BTW_CANCELLED;}return BTW_OK;}
int store(btw_container*c,const char*raw,const void*bytes,size_t count,bool remove){
    if(!c||(!remove&&count&&!bytes))return invalid("Invalid state arguments");
    return guarded([&]{auto path=logical(raw);if(!c->writable){error("Container opened read-only");return int(BTW_READ_ONLY);}
        app::require(app::mutablePath(path),"Protected resource cannot be modified");app::require(count<=64ull*1024*1024,"State exceeds 64 MiB");std::lock_guard<std::mutex>lock(c->mutex);
        app::require(!c->reader->directory(path),"Cannot replace directory with state file");for(auto p=path.find('/');p!=std::string::npos;p=path.find('/',p+1))app::require(!c->reader->exists(path.substr(0,p)),"State parent is a file");
        if(path=="config/btwcore.ini"||path=="btwcore.ini"||path=="btw/btwcore.ini")c->coreSettingsCache=nullptr;
        if(remove){if(!c->reader->exists(path))return missing(path);c->reader->store(path,std::nullopt);c->files.erase(path);}else{app::Bytes data(count);app::SecretScope<app::Bytes>wipe(data);if(count)std::memcpy(data.data(),bytes,count);c->reader->store(path,data);c->files.insert(path);c->index.file(path);}return int(BTW_OK);});
}
}
namespace btw_sdk {
void setError(const std::string&message)noexcept{error(message);}
bool beginUpdate(btw_container*c){
    std::lock_guard<std::mutex>lock(activeMutex);
    if(active||updatingContext||c->updating||c->references.load()>2){error("Close the game, its streams and other update plans before applying an update");return false;}
    c->updating=true;updatingContext=c;return true;
}
void endUpdate(btw_container*c)noexcept{std::lock_guard<std::mutex>lock(activeMutex);c->updating=false;if(updatingContext==c)updatingContext=nullptr;}
}
extern "C" {
int btw_container_open_paths(const char*image,const char*exe,int writable,btw_container**out){if(out)*out=nullptr;if(!image||!exe||!out)return invalid("Container/EXE paths required");return guarded([&]{return makeContext(app::openContainerPath(app::fs::u8path(image),writable!=0),app::readBinding(app::fs::u8path(exe)),writable!=0,out);});}
int btw_container_open_fds(int image,int exe,int writable,btw_container**out){if(out)*out=nullptr;if(image<0||exe<0||!out)return invalid("Two seekable readable descriptors required");return guarded([&]{auto boot=app::readBindingBytes(app::readBoundedFd(exe,64ull*1024*1024));return makeContext(app::duplicateContainerFd(image,writable!=0),std::move(boot),writable!=0,out,image);});}
void btw_container_retain(btw_container*c){if(c)c->references.fetch_add(1,std::memory_order_relaxed);}
void btw_container_release(btw_container*c){if(c&&c->references.fetch_sub(1,std::memory_order_acq_rel)==1)delete c;}
int btw_container_stat(btw_container*c,const char*raw,btw_file_info*out){if(!c||!out)return invalid("Invalid stat arguments");*out={};return guarded([&]{auto path=logical(raw,true);std::lock_guard<std::mutex>lock(c->mutex);return statLocked(*c,path,*out)?int(BTW_OK):missing(path);});}
int btw_container_read_at(btw_container*c,const char*raw,uint64_t offset,void*dest,size_t count,size_t*got){if(got)*got=0;if(!c||!got||(count&&!dest))return invalid("Invalid read arguments");return guarded([&]{auto path=logical(raw);std::lock_guard<std::mutex>lock(c->mutex);if(!c->reader->readCanonicalAt(path,offset,static_cast<unsigned char*>(dest),count,*got))return missing(path);return int(BTW_OK);});}
int btw_container_entries(btw_container*c,btw_entry_callback callback,void*user){if(!c||!callback)return invalid("Invalid enumeration arguments");return guarded([&]{std::vector<Entry>out;{std::lock_guard<std::mutex>lock(c->mutex);out.reserve(c->files.size());for(const auto&name:c->files){btw_file_info info{};if(statLocked(*c,name,info))out.emplace_back(name,info);}}return emit(std::move(out),callback,user);});}
int btw_container_list(btw_container*c,const char*raw,btw_entry_callback callback,void*user){if(!c||!callback)return invalid("Invalid list arguments");return guarded([&]{auto parent=logical(raw,true);std::vector<Entry>out;{std::lock_guard<std::mutex>lock(c->mutex);if(!c->index.containsDirectory(parent)||!c->reader->directory(parent))return missing(parent);for(const auto&leaf:c->index.children(parent)){auto path=parent.empty()?leaf:parent+"/"+leaf;btw_file_info info{};if(statLocked(*c,path,info))out.emplace_back(path,info);}}return emit(std::move(out),callback,user);});}
int btw_container_store(btw_container*c,const char*path,const void*data,size_t size){return store(c,path,data,size,false);}
int btw_container_delete(btw_container*c,const char*path){return store(c,path,nullptr,0,true);}
int btw_container_verify_all(btw_container*c){if(!c)return invalid("Container closed");return guarded([&]{std::lock_guard<std::mutex>lock(c->mutex);c->reader->verifyAll([](const auto&){});return int(BTW_OK);});}
int btw_container_describe(btw_container*c,char*dest,size_t capacity,size_t*required){if(required)*required=0;if(!c||!required||(capacity&&!dest))return invalid("Invalid description arguments");return guarded([&]{std::lock_guard<std::mutex>lock(c->mutex);auto&r=c->reader->releaseInfo();if(c->coreSettingsCache.is_null())c->coreSettingsCache=btw_sdk::coreSettings(*c->reader);auto json=app::json{{"format",c->reader->compactIndex()?"BTWPCK04":"BTWPCK03"},{"product",r.at("product")},{"build",r.at("build")},{"version",r.at("version")},{"client",r.at("client")},{"fileCount",uint64_t(c->files.size())},{"writable",c->writable},{"engineRequired",true},{"content",app::json{{"morrowind",c->reader->exists("Data Files/Morrowind.esm")},{"addon",c->reader->exists("Data Files/addon.esp")}}},{"btwcore",c->coreSettingsCache}}.dump();*required=json.size()+1;if(!dest&&!capacity)return int(BTW_OK);if(capacity<*required)return invalid("Description buffer too small");std::memcpy(dest,json.c_str(),*required);return int(BTW_OK);});}
const char*btw_container_last_error(){return lastError.c_str();}
void btw_container_set_active(btw_container*c){btw_container_retain(c);btw_container*old=nullptr;bool accepted=false;{std::lock_guard<std::mutex>lock(activeMutex);if(!c||!updatingContext){old=active;active=c;accepted=true;}}if(accepted)btw_container_release(old);else{btw_container_release(c);error("Container update is in progress");}}
btw_container*btw_container_acquire_active(){std::lock_guard<std::mutex>lock(activeMutex);btw_container_retain(active);return active;}
}
