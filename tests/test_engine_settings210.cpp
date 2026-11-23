#include <components/settings/settings.hpp>
#include <cassert>
#include <iostream>
int main(int argc,char **argv)
{
    assert(argc==3);
    Settings::Manager settings;
    settings.loadDefault(argv[1],false);
    settings.loadUser(argv[2]);
    assert(Settings::Manager::getFloat("viewing distance","Camera")==6000.f);
    assert(!Settings::Manager::getBool("distant terrain","Terrain"));
    assert(Settings::Manager::getBool("hand bobbing","Camera"));
    Settings::Manager::setFloat("scaling factor","GUI",1.5f);
    Settings::Manager::setBool("distant terrain","Terrain",true);
    Settings::Manager::setInt("viewing distance","Camera",81920);
    assert(Settings::Manager::getPendingChanges().size()==3);
    settings.saveUser(argv[2]);settings.clear();
    settings.loadDefault(argv[1],false);settings.loadUser(argv[2]);
    assert(Settings::Manager::getFloat("scaling factor","GUI")==1.5f);
    assert(Settings::Manager::getBool("distant terrain","Terrain"));
    assert(Settings::Manager::getFloat("viewing distance","Camera")==81920.f);
    assert(Settings::Manager::getBool("hand bobbing","Camera"));
    std::cout<<"PASS supplied user settings, independent hand option preserved, three controls persisted through reload\n";
}
