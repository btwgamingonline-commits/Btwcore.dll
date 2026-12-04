// Native MyGUI + NIF/OSG adapter for TES3MP 0.8.1 / OpenMW 0.47.0.
// This is an engine source integration, not an unverified address patch.
#include "OpenMWAuctionBridge.hpp"
#include "../client/BTWAuction.h"
#include <MyGUI.h>
#include <osg/Camera>
#include <osg/Texture2D>
#include <osg/MatrixTransform>
#include <osg/LightSource>
#include <osg/Depth>
#include <osg/Timer>
#include <osg/Program>
#include <components/myguiplatform/myguitexture.hpp>
#include <components/debug/debuglog.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>
#include "apps/openmw/mwbase/environment.hpp"
#include "apps/openmw/mwbase/world.hpp"
#include "apps/openmw/mwbase/windowmanager.hpp"
#include "apps/openmw/mwworld/manualref.hpp"
#include "apps/openmw/mwworld/class.hpp"
#include "apps/openmw/mwgui/tooltips.hpp"
#include "apps/openmw/mwgui/mode.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace BTWAuctionBridge { namespace {
constexpr auto guiMode=static_cast<MWGui::GuiMode>(0x4254);
const unsigned durationPresets[]={900,3600,21600,86400};
const char* durationNames[]={"15 минут","1 час","6 часов","24 часа"};
std::string timeLeft(unsigned seconds){char out[32];std::snprintf(out,sizeof(out),"%02u:%02u:%02u",seconds/3600,seconds/60%60,seconds%60);return out;}
std::string lotTerms(const BAItem&it){
 if(!it.mode)return "";
 std::string value="\nТорги: "+timeLeft(it.endsIn)+" до завершения";
 if(it.hasBid)value+=it.myBid?"\nВаша ставка лидирует":"\nНа лот уже сделана ставка";
 else value+="\nСтавок пока нет";
 value+="\nМинимальная ставка: "+std::to_string(it.minBid);
 if(it.mine&&it.hasBid)value+="\nСнятие лота после первой ставки запрещено";
 return value;
}
const char* currencyNames[]={"Дрейки","Обрывки двемеров","Золотые сферы","Кристаллы магии","Сферы испытаний"};
template<std::size_t N>void put(char(&out)[N],const std::string&s){std::size_t n=std::min(N-1,s.size());while(n&&n<s.size()&&(static_cast<unsigned char>(s[n])&0xc0)==0x80)--n;std::memcpy(out,s.data(),n);out[n]=0;}
bool resolveItem(BAItem& value){
 try {
  auto world=MWBase::Environment::get().getWorld();
  MWWorld::ManualRef ref(world->getStore(),value.refId,static_cast<int>(value.count));
  MWWorld::Ptr ptr=ref.getPtr();
  ptr.getCellRef().setCharge(value.charge);
  ptr.getCellRef().setEnchantmentCharge(static_cast<float>(value.enchantmentCharge));
  ptr.getCellRef().setSoul(value.soul);
  const auto& cls=ptr.getClass();const auto info=cls.getToolTipInfo(ptr,static_cast<int>(value.count));
  put(value.name,cls.getName(ptr));put(value.stats,info.text);
  put(value.model,cls.getModel(ptr));put(value.icon,cls.getInventoryIcon(ptr));
  // Names are the current localized ESM/dynamic-record names, not a guessed
  // English refId translation. The authoritative inventory state is preserved.
  return !value.name[0] ? false : true;
 }catch(const std::exception&){put(value.name,"Предмет недоступен в данных клиента");put(value.stats,"Не удалось прочитать запись предмета");return false;}
}
struct Preview {
 osg::ref_ptr<osg::Camera> camera;
 osg::ref_ptr<osg::MatrixTransform> turn;
 osg::ref_ptr<osg::Group> scene;
 std::unique_ptr<osgMyGUI::OSGTexture> guiTexture;
 std::string model;double angle=0.;unsigned framesLeft=0;bool loaded=false,visible=false;
 void create(osg::Group* parent,MyGUI::ImageBox* box,int resolution){
  osg::ref_ptr<osg::Texture2D> texture=new osg::Texture2D;
  texture->setTextureSize(resolution,resolution);texture->setInternalFormat(GL_RGBA);
  texture->setFilter(osg::Texture::MIN_FILTER,osg::Texture::LINEAR);texture->setFilter(osg::Texture::MAG_FILTER,osg::Texture::LINEAR);
  guiTexture.reset(new osgMyGUI::OSGTexture(texture));box->setRenderItemTexture(guiTexture.get());
  camera=new osg::Camera;camera->setReferenceFrame(osg::Transform::ABSOLUTE_RF);
  camera->setRenderOrder(osg::Camera::PRE_RENDER);camera->setRenderTargetImplementation(osg::Camera::FRAME_BUFFER_OBJECT);
  camera->setViewport(0,0,resolution,resolution);camera->setClearColor(osg::Vec4(0,0,0,0));
  camera->setClearMask(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);camera->attach(osg::Camera::COLOR_BUFFER,texture);
  camera->attach(osg::Camera::DEPTH_BUFFER,GL_DEPTH_COMPONENT24);camera->setComputeNearFarMode(osg::CullSettings::DO_NOT_COMPUTE_NEAR_FAR);
  camera->setAllowEventFocus(false);camera->setNodeMask(0);
  auto state=camera->getOrCreateStateSet();state->setAttributeAndModes(new osg::Program,osg::StateAttribute::OVERRIDE);
  state->setMode(GL_FOG,osg::StateAttribute::OFF|osg::StateAttribute::OVERRIDE);
  state->setMode(GL_DEPTH_TEST,osg::StateAttribute::ON);
  scene=new osg::Group;turn=new osg::MatrixTransform;scene->addChild(turn);
  osg::ref_ptr<osg::Light> light=new osg::Light;light->setLightNum(0);light->setPosition(osg::Vec4(-1,-3,4,0));
  light->setAmbient(osg::Vec4(.55f,.53f,.48f,1));light->setDiffuse(osg::Vec4(.9f,.87f,.78f,1));
  osg::ref_ptr<osg::LightSource> ls=new osg::LightSource;ls->setLight(light);ls->setLocalStateSetModes(osg::StateAttribute::ON);
  scene->addChild(ls);ls->setStateSetModes(*scene->getOrCreateStateSet(),osg::StateAttribute::ON);
  camera->addChild(scene);parent->addChild(camera);
 }
 bool load(Resource::ResourceSystem* resources,const char* path){
  model=path?path:"";turn->removeChildren(0,turn->getNumChildren());loaded=false;angle=0;framesLeft=2;
  if(model.empty()){framesLeft=2;return false;}
  try {
   auto node=resources->getSceneManager()->getInstance(model);
   auto bound=node->getBound();if(!bound.valid())return false;
   osg::ref_ptr<osg::MatrixTransform> center=new osg::MatrixTransform;
   center->setMatrix(osg::Matrix::translate(-bound.center()));center->addChild(node);turn->addChild(center);
   double r=std::max(1.,static_cast<double>(bound.radius()));
   camera->setProjectionMatrixAsOrtho(-r*1.2,r*1.2,-r*1.2,r*1.2,.1,r*8.);
   camera->setViewMatrixAsLookAt(osg::Vec3d(0,-r*3.,r*.25),osg::Vec3d(),osg::Vec3d(0,0,1));
   framesLeft=2;loaded=true;return true;
  }catch(const std::exception&){framesLeft=2;return false;}
 }
 void update(bool shown,bool hover,float dt){
  visible=shown;if(!shown){camera->setNodeMask(0);return;}
  // Static thumbnails stop drawing after their initial two traversals. Only
  // the one hovered model rotates; gameplay/physics receive no dummy objects.
  if(hover&&loaded){angle-=std::min(.1f,std::max(0.f,dt))*.9;turn->setMatrix(osg::Matrix::rotate(angle,osg::Vec3(0,0,1)));framesLeft=2;}
  camera->setNodeMask(framesLeft?~0u:0u);if(framesLeft)--framesLeft;
 }
 void destroy(osg::Group* parent,MyGUI::ImageBox* box){box->setRenderItemTexture(nullptr);if(camera)parent->removeChild(camera);guiTexture.reset();camera=nullptr;turn=nullptr;scene=nullptr;}
};
struct Api {
 decltype(&BTWAuction_Initialize) init=nullptr;decltype(&BTWAuction_Tick) tick=nullptr;
 decltype(&BTWAuction_Shutdown) shutdown=nullptr;decltype(&BTWAuction_ServerMessage) message=nullptr;
 decltype(&BTWAuction_Action) action=nullptr;decltype(&BTWAuction_SetOffer) offer=nullptr;
 decltype(&BTWAuction_SetSale) sale=nullptr;decltype(&BTWAuction_InventoryApplied) inventoryApplied=nullptr;
 decltype(&BTWAuction_GetABI) abi=nullptr;decltype(&BTWAuction_GetFrame) frame=nullptr;
};
class Bridge {
public:
 Api api;void* library=nullptr;osg::ref_ptr<osg::Group> parent;Resource::ResourceSystem*resources=nullptr;
 bool(*send)(const char*)=nullptr;bool(*logged)()=nullptr;
 MyGUI::Widget*anchor=nullptr;MyGUI::Button*hud=nullptr;MyGUI::Widget*root=nullptr,*quote=nullptr;
 std::array<MyGUI::Button*,28>slots{};std::array<MyGUI::ImageBox*,29>images{};
 std::array<MyGUI::TextBox*,28>labels{};std::array<Preview,29>previews;
 std::array<MyGUI::ImageBox*,14>bidBadges{};
 MyGUI::TextBox *heading=nullptr,*details=nullptr,*status=nullptr,*balances=nullptr,*quoteText=nullptr;
 MyGUI::EditBox *amount=nullptr,*price=nullptr;MyGUI::Button*prepare=nullptr,*confirm=nullptr,*abort=nullptr;
 std::array<MyGUI::Button*,5>currencies{};std::array<MyGUI::Button*,4>arrows{};
 std::array<MyGUI::Button*,2>modes{};MyGUI::Button*duration=nullptr;MyGUI::TextBox*priceCaption=nullptr;
 unsigned currency=1;int lastW=0,lastH=0;float dt=0.;bool modalOwned=false,broken=false;std::chrono::steady_clock::time_point nextAnchorSearch{};unsigned displaySource=0,displayId=0,displayVersion=0,dragSlot=1000;BAItem dragItem{};BAFrame last{};
 ~Bridge(){
  if(library){
   #ifdef _WIN32
   FreeLibrary(static_cast<HMODULE>(library));
   #else
   dlclose(library);
   #endif
  }
 }
 MyGUI::TextBox* text(MyGUI::Widget*p,int x,int y,int w,int hh,const std::string&caption){
  auto v=p->createWidget<MyGUI::TextBox>("NormalText",x,y,w,hh,MyGUI::Align::Default);
  v->setCaption(caption);v->setNeedMouseFocus(false);v->setTextColour(MyGUI::Colour(.82f,.77f,.62f));return v;
 }
 MyGUI::Button* button(MyGUI::Widget*p,int x,int y,int w,int hh,const std::string&caption,unsigned action){
  auto b=p->createWidget<MyGUI::Button>("MW_Button",x,y,w,hh,MyGUI::Align::Default);
  b->setCaption(caption);b->setUserData(action);b->eventMouseButtonClick+=MyGUI::newDelegate(this,&Bridge::click);return b;
 }
 void create(){
  root=MyGUI::Gui::getInstance().createWidget<MyGUI::Widget>("MW_Dialog",0,0,1200,840,MyGUI::Align::Default,"Windows","BTWAuction_Main");
  heading=text(root,22,12,1100,28,"ТОРГОВЫЙ ДОМ");button(root,1120,8,54,30,"×",BA_CLOSE);
  text(root,58,46,1000,24,"Аукцион — два ряда лотов");
  for(unsigned i=0;i<28;i++){
   int y=i<14?76:570;unsigned j=i%14;int x=58+(j%7)*154;y+=(j/7)*118;
   slots[i]=button(root,x,y,144,108,"",100+i);
   images[i]=slots[i]->createWidget<MyGUI::ImageBox>("ImageBox",10,3,124,78,MyGUI::Align::Default);
   images[i]->setNeedMouseFocus(false);labels[i]=text(slots[i],4,80,136,24,"");
   labels[i]->setTextAlign(MyGUI::Align::Center);previews[i].create(parent,images[i],128);
   if(i<14){bidBadges[i]=slots[i]->createWidget<MyGUI::ImageBox>("ImageBox",116,5,22,22,MyGUI::Align::Default);bidBadges[i]->setImageTexture("textures/btwauction/bid_active.png");bidBadges[i]->setNeedMouseFocus(false);bidBadges[i]->setVisible(false);}
   slots[i]->eventMouseButtonPressed+=MyGUI::newDelegate(this,&Bridge::press);slots[i]->eventMouseButtonReleased+=MyGUI::newDelegate(this,&Bridge::release);
  }
  arrows[0]=button(root,8,160,40,48,"<",BA_MARKET_PREV);arrows[1]=button(root,1144,160,40,48,">",BA_MARKET_NEXT);
  arrows[2]=button(root,8,660,40,48,"<",BA_INVENTORY_PREV);arrows[3]=button(root,1144,660,40,48,">",BA_INVENTORY_NEXT);
  text(root,58,540,1000,24,"Ваш инвентарь — два ряда предметов");
  balances=text(root,24,320,330,32,"");balances->setProperty("MultiLine","true");
  text(root,24,355,125,24,"Количество");priceCaption=text(root,24,386,125,24,"Цена за лот");
  amount=root->createWidget<MyGUI::EditBox>("MW_TextBoxEditWithBorder",158,353,160,28,MyGUI::Align::Default);amount->setCaption("1");amount->setMaxTextLength(10);
  price=root->createWidget<MyGUI::EditBox>("MW_TextBoxEditWithBorder",158,384,160,28,MyGUI::Align::Default);price->setCaption("1");price->setMaxTextLength(10);
  modes[0]=button(root,24,416,158,28,"Фикс. цена",300);modes[1]=button(root,189,416,158,28,"Торги",301);
  duration=button(root,24,446,323,27,"Срок: 1 час",302);
  for(unsigned i=0;i<5;i++)currencies[i]=button(root,24+(i%2)*165,476+(i/2)*21,160,20,currencyNames[i],200+i);
  auto box=root->createWidget<MyGUI::Widget>("MW_Box",390,317,260,218,MyGUI::Align::Default);
  images[28]=box->createWidget<MyGUI::ImageBox>("ImageBox",5,5,250,208,MyGUI::Align::Default);previews[28].create(parent,images[28],256);
  details=text(root,688,318,470,205,"");details->setProperty("MultiLine","true");details->setProperty("WordWrap","true");
  prepare=button(root,880,535,270,28,"Выбрать предмет",BA_PREPARE);
  status=text(root,22,809,810,25,"");button(root,996,807,180,28,"Обновить",BA_REFRESH);
  quote=root->createWidget<MyGUI::Widget>("MW_Dialog",285,285,630,245,MyGUI::Align::Default);
  quoteText=text(quote,20,20,590,150,"");quoteText->setProperty("MultiLine","true");quoteText->setProperty("WordWrap","true");
  confirm=button(quote,20,185,270,38,"Подтвердить",BA_CONFIRM);abort=button(quote,330,185,275,38,"Отмена",BA_CANCEL);
  quote->setVisible(false);root->setVisible(false);
 }
 static MyGUI::Widget* find(MyGUI::Widget*p,const std::string&name,int&budget){
  if(!p||--budget<0)return nullptr;
  if(p->getName()==name||p->getName().find("Boosty")!=std::string::npos||p->getName().find("boosty")!=std::string::npos)return p;
  for(std::size_t i=0;i<p->getChildCount();i++)if(auto w=find(p->getChildAt(i),name,budget))return w;return nullptr;
 }
 void hudButton(){
  if(!logged()){if(hud)hud->setVisible(false);return;}
  if(!anchor){auto now=std::chrono::steady_clock::now();if(now<nextAnchorSearch)return;nextAnchorSearch=now+std::chrono::seconds(2);auto it=MyGUI::Gui::getInstance().getEnumerator();int budget=4096;while(it.next()&&budget>0)if((anchor=find(it.current(),"Boosty",budget)))break;}
  if(!anchor)return;
  if(!hud){hud=MyGUI::Gui::getInstance().createWidget<MyGUI::Button>("MW_Button",0,0,36,36,MyGUI::Align::Default,"HUD","BTWAuction_HUD");
   hud->setUserData(static_cast<unsigned>(BA_OPEN));hud->eventMouseButtonClick+=MyGUI::newDelegate(this,&Bridge::click);
   auto im=hud->createWidget<MyGUI::ImageBox>("ImageBox",3,3,30,30,MyGUI::Align::Default);im->setImageTexture("textures/btwauction/auction_button.png");im->setNeedMouseFocus(false);
  }
  auto point=anchor->getAbsolutePosition();hud->setPosition(point.left+anchor->getWidth()+6,point.top);hud->setVisible(logged()&&anchor->getInheritedVisible());
 }
 bool hover(MyGUI::Widget*w){for(auto p=MyGUI::InputManager::getInstance().getMouseFocusWidget();p;p=p->getParent())if(p==w)return true;return false;}
 void press(MyGUI::Widget*w,int,int,MyGUI::MouseButton button){
  if(button!=MyGUI::MouseButton::Left)return;unsigned a=*w->getUserData<unsigned>();
  const BAFrame*f=api.frame();if(f->pending||f->quoteToken||f->syncSeconds||a<100||a>=128)return;
  unsigned i=a-100;const BAItem*it=i<14?(i<f->marketCount?&f->market[i]:nullptr):(i-14<f->inventoryCount?&f->inventory[i-14]:nullptr);
  if(!it)return;dragSlot=i;dragItem=*it;api.action(i<14?BA_SELECT_MARKET:BA_SELECT_INVENTORY,i%14);
 }
 void release(MyGUI::Widget*,int,int,MyGUI::MouseButton button){
  if(button!=MyGUI::MouseButton::Left||dragSlot>=28)return;unsigned i=dragSlot;dragSlot=1000;
  if(!hover(images[28]))return;const BAFrame*f=api.frame();
  const BAItem*it=i<14?(i<f->marketCount?&f->market[i]:nullptr):(i-14<f->inventoryCount?&f->inventory[i-14]:nullptr);
  if(!it||it->id!=dragItem.id||it->version!=dragItem.version||std::strcmp(it->refId,dragItem.refId)||it->charge!=dragItem.charge||std::strcmp(it->soul,dragItem.soul)||it->enchantmentCharge!=dragItem.enchantmentCharge)return;
  last=*f;click(prepare); // Drop into the trade area creates a QUOTE, never a debit.
 }
 void click(MyGUI::Widget*w){
  auto a=*w->getUserData<unsigned>();
  const auto&f=*api.frame();
  if(a>=100&&a<128){api.action(a<114?BA_SELECT_MARKET:BA_SELECT_INVENTORY,a<114?a-100:a-114);return;}
  if(a>=200&&a<205){if(!f.pending&&!f.quoteToken&&!f.syncSeconds&&f.selectionSource==2)currency=a-199;return;}
  if(a==300||a==301){api.sale(a-300,f.durationSeconds);return;}
  if(a==302){unsigned i=0;while(i<4&&durationPresets[i]!=f.durationSeconds)++i;api.sale(f.saleMode,durationPresets[(i+1)%4]);return;}
  if(a==BA_PREPARE){
   auto parse=[](const MyGUI::UString&s)->unsigned{auto text=s.asUTF8();if(text.empty()||text.size()>10)return 0;uint64_t n=0;for(auto c:text){if(c<'0'||c>'9')return 0;n=n*10+c-'0';if(n>1000000000)return 0;}return static_cast<unsigned>(n);};
   if(f.selectionSource==2){if(!api.offer(parse(amount->getCaption()),parse(price->getCaption()),currency))return;}
   else if(f.selectionSource==1&&f.selectionIndex<f.marketCount){const auto&it=f.market[f.selectionIndex];if(it.mode&&!it.mine&&!api.offer(1,parse(price->getCaption()),it.currency))return;}
  }
  api.action(a,0);
 }
 void modal(bool on){
  auto wm=MWBase::Environment::get().getWindowManager();
  if(on&&!modalOwned){if(!root)create();wm->pushGuiMode(guiMode);MyGUI::InputManager::getInstance().addWidgetModal(root);modalOwned=true;}
  if(!on&&modalOwned){if(root)MyGUI::InputManager::getInstance().removeWidgetModal(root);wm->removeGuiMode(guiMode,true);modalOwned=false;}
 }
 void render(const BAFrame&f){
  if(broken)return;hudButton();last=f;if(!root&&!f.visible)return;if(!root)create();
  auto wm=MWBase::Environment::get().getWindowManager();
  if(f.visible&&modalOwned&&!wm->containsMode(guiMode)){api.action(BA_CLOSE,0);return;}
  root->setVisible(f.visible!=0);
  if(!f.visible){for(auto&p:previews)if(p.camera)p.camera->setNodeMask(0);return;}
  // Use the client's UI scale. Large layouts fit inside the actual GUI view.
  const auto screen=MyGUI::RenderManager::getInstance().getViewSize();
  if(lastW!=screen.width||lastH!=screen.height){
   // MyGUI 3.x has no arbitrary widget scaling: retain a 1200x840 logical
   // layout and scale coordinates once on viewport change.
   float scale=std::min(1.f,std::min((screen.width-12)/1200.f,(screen.height-12)/840.f));
   if(lastW){ // Restore canonical geometry before applying another scale.
    if(modalOwned)MyGUI::InputManager::getInstance().removeWidgetModal(root);MyGUI::Gui::getInstance().destroyWidget(root);root=nullptr;
    for(auto&p:previews){if(p.camera)parent->removeChild(p.camera);p=Preview{};}create();if(modalOwned)MyGUI::InputManager::getInstance().addWidgetModal(root);
   }
   auto resize=[scale](auto&&self,MyGUI::Widget*w)->void{for(std::size_t i=0;i<w->getChildCount();i++)self(self,w->getChildAt(i));auto c=w->getCoord();w->setCoord(int(c.left*scale),int(c.top*scale),std::max(1,int(c.width*scale)),std::max(1,int(c.height*scale)));};
   resize(resize,root);root->setPosition((screen.width-root->getWidth())/2,(screen.height-root->getHeight())/2);root->setVisible(true);lastW=screen.width;lastH=screen.height;
  }
  unsigned loads=0;const BAItem* hovered=nullptr;
  for(unsigned i=0;i<28;i++){
   const BAItem*it=i<14?(i<f.marketCount?&f.market[i]:nullptr):(i-14<f.inventoryCount?&f.inventory[i-14]:nullptr);
   slots[i]->setEnabled(it&&!f.pending&&!f.quoteToken);if(i<14)bidBadges[i]->setVisible(it&&it->hasBid);labels[i]->setCaption("");
   if(it){
    slots[i]->setUserString("ToolTipType","Layout");slots[i]->setUserString("ToolTipLayout","TextToolTipOneLine");slots[i]->setUserString("Caption_TextOneLine",std::string(it->name)+lotTerms(*it));if(hover(slots[i]))hovered=it;
    if(previews[i].model!=it->model&&loads<2){previews[i].load(resources,it->model);loads++;}
    std::string title=std::to_string(i<14?it->price:it->count);if(i<14&&it->currency>=1&&it->currency<=5){const char*ab[]={" Др"," ОД"," ЗС"," КМ"," СИ"};title+=ab[it->currency-1];}
    if(it->blocked)title="Не продаётся";else if(it->busy)title="Резерв";
    labels[i]->setTextColour(it->hasBid?MyGUI::Colour(1.f,.82f,.18f):MyGUI::Colour(.82f,.77f,.62f));labels[i]->setCaption(title);slots[i]->setAlpha(it->blocked?.4f:1.f);
   }
   // Do not show a stale preview while its new NIF waits for the load budget.
   images[i]->setVisible(it&&it->model[0]&&previews[i].model==it->model);
   previews[i].update(it&&it->model[0]&&previews[i].model==it->model,hover(slots[i]),dt);
  }
  const BAItem*selected=f.selectionSource==1&&f.selectionIndex<f.marketCount?&f.market[f.selectionIndex]:f.selectionSource==2&&f.selectionIndex<f.inventoryCount?&f.inventory[f.selectionIndex]:nullptr;
  const bool waiting=f.pending||f.quoteToken||f.syncSeconds;
  const bool selling=f.selectionSource==2;
  const bool bidding=selected&&f.selectionSource==1&&selected->mode&&!selected->mine;
  if(selected){
   bool changed=displaySource!=f.selectionSource||displayId!=selected->id||displayVersion!=selected->version;
   if(f.selectionSource==1){
    amount->setCaption(std::to_string(selected->count));currency=selected->currency;
    if(!bidding||changed)price->setCaption(std::to_string(bidding?std::max(f.price,selected->minBid):selected->price));
   }else if(changed){amount->setCaption("1");price->setCaption(std::to_string(f.price));currency=f.currency;}
   displaySource=f.selectionSource;displayId=selected->id;displayVersion=selected->version;
   if(previews[28].model!=selected->model)previews[28].load(resources,selected->model);
   images[28]->setVisible(selected->model[0]!=0);previews[28].update(selected->model[0]!=0,hover(images[28]),dt);details->setCaptionWithReplacing(std::string(selected->name)+"\n"+selected->stats+lotTerms(*selected));
   prepare->setCaption(selling?f.saleMode?"Выставить на торги":"Выставить на продажу":selected->mine?selected->hasBid?"На лоте есть ставка":"Забрать свой лот":bidding?"Сделать ставку":"Купить лот");
  }else{images[28]->setVisible(false);previews[28].update(false,false,dt);details->setCaption("Выберите предмет");prepare->setCaption("Выбрать предмет");}
  bool eligible=selected&&!selected->blocked&&!selected->busy&&!(selected->mine&&selected->hasBid)&&!(bidding&&(!selected->endsIn||selected->minBid>1000000000u));
  prepare->setEnabled(eligible&&!waiting);
  price->setEnabled((selling||bidding)&&!waiting);amount->setEnabled(selling&&!waiting);
  priceCaption->setCaption(bidding?"Ваша ставка":selling&&f.saleMode?"Старт. цена":"Цена за лот");
  for(unsigned i=0;i<2;i++){modes[i]->setEnabled(selling&&!waiting);modes[i]->setStateSelected(f.saleMode==i);}
  unsigned di=0;while(di<3&&durationPresets[di]!=f.durationSeconds)++di;
  duration->setCaption(std::string("Срок торгов: ")+durationNames[di]);duration->setEnabled(selling&&f.saleMode&&!waiting);
  if(currency<1||currency>5)currency=1;
  std::string money=std::string("Баланс: ")+std::to_string(f.balances[currency-1])+" "+currencyNames[currency-1];
  for(unsigned i=0;i<5;i++){currencies[i]->setUserString("ToolTipType","Layout");currencies[i]->setUserString("ToolTipLayout","TextToolTipOneLine");currencies[i]->setUserString("Caption_TextOneLine",std::string(currencyNames[i])+": "+std::to_string(f.balances[i]));currencies[i]->setStateSelected(currency==i+1);currencies[i]->setEnabled(selling&&!waiting);}
  if(hovered)details->setCaptionWithReplacing(std::string(hovered->name)+"\n"+hovered->stats+lotTerms(*hovered));
  balances->setCaption(money);status->setCaption(f.syncSeconds?"Синхронизация инвентаря: "+std::to_string(f.syncSeconds)+" сек. Ожидание подтверждения клиента.":std::string(f.status));
  quote->setVisible(f.quoteToken!=0);if(f.quoteToken){
   BAItem q{};put(q.refId,f.quoteRef);q.count=f.quoteCount;q.charge=-1;q.enchantmentCharge=-1;resolveItem(q);
   std::string verb=f.quoteKind==1?"Купить":f.quoteKind==2?f.quoteMode?"Выставить на торги":"Выставить":f.quoteKind==4?"Сделать ставку на":"Вернуть в инвентарь";
   std::string terms=f.quoteKind==3?"Возврат без оплаты":"Цена за весь лот: "+std::to_string(f.quotePrice)+"\nВалюта: "+currencyNames[f.quoteCurrency-1];
   if(f.quoteKind==4)terms="Ставка за весь лот: "+std::to_string(f.quotePrice)+" "+currencyNames[f.quoteCurrency-1]+"\nБудет удержано сейчас: "+std::to_string(f.quoteDebit)+"\nПри перебитии ставки удержанная сумма вернётся.";
   else if(f.quoteKind==2&&f.quoteMode)terms+="\nСрок торгов: "+timeLeft(f.quoteDuration)+". Снятие возможно до первой ставки.";
   quoteText->setCaption(verb+" «"+q.name+"» ×"+std::to_string(f.quoteCount)+"?\n"+terms+"\nПодтверждение: "+std::to_string(f.quoteSeconds)+" сек.");
   confirm->setEnabled(!f.pending&&!f.syncSeconds&&f.quoteSeconds>0);abort->setEnabled(!f.pending);
  }

 }
 void destroy(){
  for(unsigned i=0;i<previews.size();i++)if(images[i])previews[i].destroy(parent,images[i]);
  if(root)MyGUI::Gui::getInstance().destroyWidget(root);if(hud)MyGUI::Gui::getInstance().destroyWidget(hud);root=nullptr;hud=nullptr;
 }
};
std::unique_ptr<Bridge> instance;
}
bool start(osg::Group*parent,Resource::ResourceSystem*resources,bool(*send)(const char*),bool(*logged)(),MyGUI::Widget*anchor,const char*path){
 if(instance||!parent||!resources||!send||!logged)return false;
 auto b=std::make_unique<Bridge>();b->parent=parent;b->resources=resources;b->send=send;b->logged=logged;b->anchor=anchor;
#ifdef _WIN32
 b->library=LoadLibraryA(path);
 auto sym=[&](const char*n){return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(b->library),n));};
#else
 b->library=dlopen(path,RTLD_NOW|RTLD_LOCAL);auto sym=[&](const char*n){return dlsym(b->library,n);};
#endif
 if(!b->library)return false;
#define LOAD(field,name) b->api.field=reinterpret_cast<decltype(b->api.field)>(sym(name));if(!b->api.field)return false
 LOAD(frame,"BTWAuction_GetFrame");LOAD(abi,"BTWAuction_GetABI");LOAD(init,"BTWAuction_Initialize");LOAD(tick,"BTWAuction_Tick");LOAD(shutdown,"BTWAuction_Shutdown");LOAD(message,"BTWAuction_ServerMessage");LOAD(action,"BTWAuction_Action");LOAD(offer,"BTWAuction_SetOffer");LOAD(sale,"BTWAuction_SetSale");LOAD(inventoryApplied,"BTWAuction_InventoryApplied");
#undef LOAD
 if(b->api.abi()!=BA_ABI)return false;
 BAHost host{};host.size=sizeof(host);host.abi=BA_ABI;host.user=b.get();
 host.milliseconds=[](void*)->uint64_t{return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());};
 host.loggedIn=[](void*p)->int{return static_cast<Bridge*>(p)->logged();};
 host.send=[](void*p,const char*s)->int{try{return static_cast<Bridge*>(p)->send(s);}catch(...){return 0;}};
 host.render=[](void*p,const BAFrame*f){auto b=static_cast<Bridge*>(p);try{b->render(*f);}catch(const std::exception&e){b->broken=true;Log(Debug::Error)<<"BTWAuction GUI: "<<e.what();b->api.action(BA_CLOSE,0);}};
 host.modal=[](void*p,int on){auto b=static_cast<Bridge*>(p);try{b->modal(on!=0);}catch(const std::exception&e){b->broken=true;Log(Debug::Error)<<"BTWAuction modal: "<<e.what();}};
 host.resolve=[](void*,BAItem*it)->int{return resolveItem(*it);};
 host.shutdown=[](void*p){try{static_cast<Bridge*>(p)->destroy();}catch(...){}};
 if(!b->api.init(&host))return false;instance=std::move(b);return true;
}
void frame(float dt){if(instance){instance->dt=dt;instance->api.tick();}}
void nativeFrame(float dt,osg::Group*parent,Resource::ResourceSystem*resources){
 static auto next=std::chrono::steady_clock::time_point{};auto now=std::chrono::steady_clock::now();
 if(!instance&&now>=next){next=now+std::chrono::seconds(5);start(parent,resources,nativeSend,nativeLogged);}
 frame(dt);
}
bool serverMessage(const char*s,std::size_t n){return instance&&instance->api.message(s,n)!=0;}
void inventoryApplied(unsigned token){if(instance)instance->api.inventoryApplied(token);}
bool inventoryRecordAvailable(const char*id){
 try{if(!id||!*id)return false;MWWorld::ManualRef ref(MWBase::Environment::get().getWorld()->getStore(),id,1);return !ref.getPtr().isEmpty();}
 catch(...){return false;}
}
void setBoostyAnchor(MyGUI::Widget*w){if(instance)instance->anchor=w;}
void stop(){if(!instance)return;instance->api.shutdown();instance.reset();}
}
