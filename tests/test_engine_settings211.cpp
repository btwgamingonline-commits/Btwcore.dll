#include <cassert>
#include <iostream>
#include <components/settings/settings.hpp>

int main(int argc,char **argv)
{
    assert(argc==3);
    Settings::Manager settings;
    settings.loadDefault(argv[1],false);
    settings.loadUser(argv[2]);
    assert(Settings::Manager::getInt("viewing distance","Camera")==95902);
    assert(Settings::Manager::getBool("distant terrain","Terrain"));
    assert(Settings::Manager::getFloat("scaling factor","GUI")==1.0f);
    assert(Settings::Manager::getBool("hand bobbing","Camera"));
    Settings::Manager::setInt("viewing distance","Camera",112640);
    auto delta=Settings::Manager::getPendingChanges();
    assert(delta.size()==1 && delta.begin()->first=="Camera" && delta.begin()->second=="viewing distance");
    Settings::Manager::setFloat("scaling factor","GUI",1.5f);
    settings.saveUser(argv[2]);settings.clear();
    settings.loadDefault(argv[1],false);settings.loadUser(argv[2]);
    assert(Settings::Manager::getInt("viewing distance","Camera")==112640);
    assert(Settings::Manager::getFloat("scaling factor","GUI")==1.5f);
    assert(Settings::Manager::getBool("distant terrain","Terrain"));
    std::cout<<"PASS supplied distance, terrain paging, only camera changed while sliding, HUD scale round trip\n";
}
