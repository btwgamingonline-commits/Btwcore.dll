// Unmodified TES3MP NIF parser; no PyFFI and no substitute loader.
#include <components/nif/niffile.hpp>
#include <components/nif/node.hpp>
#include <components/nif/extra.hpp>
#include <fstream>
#include <iomanip>
#include <iostream>
static void need(bool b){if(!b)throw std::runtime_error("incompatible cloud structure");}
static int textureIndex(const std::string &s){const char* names[]={"cloud1","cloud2","cloud3","mist1","mist2","mist3"};for(int i=0;i<6;++i)if(s.find(names[i])!=s.npos)return i;throw std::runtime_error("unknown cloud DDS");}
int main(int argc,char**argv){try{
 bool sky63=argc==3&&std::string(argv[1])=="--sky63";
 bool cards=argc==3&&std::string(argv[1])=="--cards";bool rings=argc>=3&&std::string(argv[1])=="--ring-fit";bool reset=argc==3&&std::string(argv[1])=="--root-reset62";int begin=cards||rings||reset||sky63?2:1;
 for(int a=begin;a<argc;++a){
  auto stream=std::make_shared<std::ifstream>(argv[a],std::ios::binary);if(!*stream)throw std::runtime_error("cannot open NIF");Nif::NIFFile f(stream,argv[a]);need(f.getVersion()==Nif::NIFFile::VER_MW&&f.numRoots()==1);
  auto recordRoot=f.getRoot();auto root=dynamic_cast<Nif::NiNode*>(recordRoot);if(cards)need(root);
  if(reset){need(root&&root->trafo.isIdentity());std::cout<<"NATIVE_ROOT_RESET identity scale1 offset0\n";continue;}
  if(rings){
   need(root&&root->name=="BTW62 ring fit root"&&root->trafo.isIdentity()&&root->children.length()==1);
   auto child=dynamic_cast<Nif::NiNode*>(root->children[0].getPtr());need(child&&child->recIndex!=0);
   auto &t=child->trafo;std::cout<<"RING_FIT "<<std::quoted(argv[a])<<" "<<t.scale<<" "<<t.pos.x()<<" "<<t.pos.y()<<" "<<t.pos.z();
   for(int i=0;i<3;i++)for(int j=0;j<3;j++)std::cout<<" "<<t.rotation.mValues[i][j];std::cout<<"\n";continue;
  }
  if(sky63){
   need(root&&root->trafo.isIdentity()&&root->children.length()==1);
   auto shape=dynamic_cast<Nif::NiTriShape*>(root->children[0].getPtr());need(shape&&!shape->data.empty());
   auto data=dynamic_cast<Nif::NiTriShapeData*>(shape->data.getPtr());need(data&&data->uvlist.size()==1&&data->colors.size()==data->vertices.size());
   std::string texture;
   for(size_t j=0;j<shape->props.length();j++)if(auto t=dynamic_cast<Nif::NiTexturingProperty*>(shape->props[j].getPtr())){need(t->textures.size()>0&&!t->textures[0].texture.empty());texture=t->textures[0].texture->filename;}
   need(!texture.empty());std::cout<<data->vertices.size()<<" "<<data->triangles.size()<<" "<<std::quoted(texture)<<"\n";
   for(size_t j=0;j<data->vertices.size();j++){auto v=data->vertices[j];auto uv=data->uvlist[0][j];std::cout<<v.x()<<" "<<v.y()<<" "<<v.z()<<" "<<uv.x()<<" "<<uv.y()<<" "<<data->colors[j].a()<<"\n";}
   for(auto i:data->triangles)std::cout<<i<<" ";std::cout<<"\n";continue;
  }
  if(cards){std::cout<<root->children.length()<<"\n";
   for(size_t i=0;i<root->children.length();++i){auto card=dynamic_cast<Nif::NiNode*>(root->children[i].getPtr());need(card&&card->recType==Nif::RC_NiBillboardNode&&card->children.length()==1);auto shape=dynamic_cast<Nif::NiTriShape*>(card->children[0].getPtr());need(shape&&!shape->data.empty());auto d=dynamic_cast<Nif::NiTriShapeData*>(shape->data.getPtr());need(d&&d->vertices.size()==4&&d->colors.size()==4&&d->uvlist.size()==1&&d->uvlist[0].size()==4&&d->triangles.size()==6);
    int texture=-1;for(size_t j=0;j<shape->props.length();++j)if(auto t=dynamic_cast<Nif::NiTexturingProperty*>(shape->props[j].getPtr())){need(t->textures.size()>0&&!t->textures[0].texture.empty());texture=textureIndex(t->textures[0].texture->filename);}need(texture>=0);
    auto t=card->trafo.pos;std::cout<<t.x()<<" "<<t.y()<<" "<<t.z()<<" "<<d->colors[0].a()<<" "<<texture<<"\n";
    for(int j=0;j<4;++j){auto v=d->vertices[j];auto uv=d->uvlist[0][j];std::cout<<v.x()<<" "<<v.y()<<" "<<v.z()<<" "<<uv.x()<<" "<<uv.y()<<"\n";}
   }
  }else{
   std::cout<<"FILE "<<std::quoted(argv[a])<<" "<<f.numRecords()<<" "<<recordRoot->recName<<" "<<(root?root->flags:0)<<" "<<f.getUseSkinning()<<"\n";
   unsigned geometry=0;
   for(size_t i=0;i<f.numRecords();++i){auto r=f.getRecord(i);
    if(auto c=dynamic_cast<Nif::NiKeyframeController*>(r))std::cout<<"CTRL "<<i<<" "<<c->flags<<" "<<c->frequency<<" "<<c->phase<<" "<<c->timeStart<<" "<<c->timeStop<<"\n";
    if(auto k=dynamic_cast<Nif::NiTextKeyExtraData*>(r))for(auto &v:k->list)std::cout<<"KEY "<<v.time<<" "<<std::quoted(v.text)<<"\n";
    if(auto d=dynamic_cast<Nif::NiGeometryData*>(r)){++geometry;need(d->uvlist.size()<16);for(auto &uv:d->uvlist)need(uv.size()==d->vertices.size());}
   }
   std::cout<<"GEOMETRIES "<<geometry<<"\n";
  }
 }
 return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
