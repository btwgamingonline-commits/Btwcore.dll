#include "core_settings.hpp"
#include "btw/core_config.hpp"
namespace btw_sdk {
app::json coreSettings(app::Container& container) {
 auto values=btw_config::defaults();
 for(const auto* path:{"BTWCore.ini","Data Files/BTWCore.ini","BTW/BTWCore.ini","Data Files/BTW/BTWCore.ini","config/BTWCore.ini","Data Files/config/BTWCore.ini"}) {
  if(!container.exists(path))continue;
  if(container.size(path)<=256*1024) {const auto bytes=container.readAll(path,256*1024);btw_config::merge(values,btw_config::parse(std::string(bytes.begin(),bytes.end())));}break;
 }
 return app::json{{"schemaVersion",1},{"values",values}};
}
}
