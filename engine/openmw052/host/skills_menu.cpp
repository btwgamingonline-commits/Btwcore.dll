#include "skills_menu.hpp"
#include "core_module.hpp"
#include "legacy_session.hpp"

#include "skills/mobile_skill_layout32.hpp"
#include "skills/skills_policy.hpp"

#include <apps/openmw/mwbase/environment.hpp>
#include <apps/openmw/mwbase/windowmanager.hpp>
#include <apps/openmw/mwbase/world.hpp>
#include <apps/openmw/mwmechanics/creaturestats.hpp>
#include <apps/openmw/mwmechanics/spells.hpp>
#include <apps/openmw/mwmechanics/spellutil.hpp>
#include <apps/openmw/mwworld/class.hpp>
#include <apps/openmw/mwworld/esmstore.hpp>
#include <apps/openmw/mwworld/inventorystore.hpp>
#include <components/esm3/loadmgef.hpp>
#include <components/esm3/loadspel.hpp>
#include <components/files/openfile.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/vfs/manager.hpp>

#include <MyGUI.h>
#include <boost/property_tree/ini_parser.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <utility>

namespace BTW::Online::SkillMenu
{
    namespace
    {
        namespace Policy = ::BTW::Skills::Policy;
        namespace Catalog = ::BTW::Skills::Catalog;
        namespace MobileLayout32 = ::BTW::Skills::MobileLayout32;

        Session* session = nullptr;
        boost::property_tree::ptree config;
        Policy::State state;
        Policy::ForgeState forge;
        const auto& current = forge.profile;
        const auto& handToken = forge.handToken;
        const auto& handPage = forge.handPage;
        const auto& handPages = forge.handPages;
        const auto& handIds = forge.handIds;
        const auto& spellPage = forge.spellPage;
        const auto& spellPages = forge.spellPages;
        const auto& spellIds = forge.spellIds;
        const auto& forgeStatus = forge.status;
        unsigned long long requestAt = 0, forgeAt = 0, lastPoll = 0;
        int nonce = 0, forgeNonce = 0, waiting = 0, forgeWaiting = 0, handTarget = 0;
        int selectedClass = 1, selectedNode = 1, selectedCommon = -1;

        auto nowMs()
        {
            return std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
        }

        MWBase::WindowManager& windowManager() { return *MWBase::Environment::get().getWindowManager(); }
        MWBase::World& world() { return *MWBase::Environment::get().getWorld(); }
        MWWorld::Ptr player() { return world().getPlayerPtr(); }
        bool inWorld() { return !player().isEmpty() && player().isInCell(); }
        bool loggedIn()
        {
            int revision = -1;
            return session && session->state() == Session::State::Connected
                && session->global("btw_sk_revision", revision) && revision >= 0;
        }
        bool windowsOpen() { return windowManager().isGuiMode(); }
        int level(int classId, int nodeId) { return Policy::level(state, classId, nodeId); }

        void showWindow(MyGUI::Widget* widget, bool visible)
        {
            widget->setVisible(visible);
            if (visible)
                windowManager().pushGuiMode(MWGui::GM_BtwSkills);
            else if (windowManager().containsMode(MWGui::GM_BtwSkills))
                windowManager().removeGuiMode(MWGui::GM_BtwSkills);
        }

        bool resourceExists(std::string_view path)
        {
            return MWBase::Environment::get().getResourceSystem()->getVFS()->exists(VFS::Path::Normalized(path));
        }

        bool read(const std::string& key, int& value) { return session->global(key, value); }
        bool pending() { return waiting != 0 && nowMs() - requestAt < 8000; }
        bool forgeBusy() { return forgeWaiting != 0 && nowMs() - forgeAt < 5000; }

        bool request(int action, int classId = 0, int nodeId = 0)
        {
            if (!loggedIn() || pending())
                return false;
            nonce = nonce == 8388607 ? 1 : nonce + 1;
            if (!Core::requestSkill(action, nonce, classId, nodeId))
                return false;
            waiting = nonce;
            requestAt = nowMs();
            return true;
        }

        bool forgeRequest(std::string_view verb, int value = 0)
        {
            if (!loggedIn() || forgeBusy())
                return false;
            forgeNonce = forgeNonce == 8388607 ? 1 : forgeNonce + 1;
            std::string command = "/btwspellforge " + std::string(verb) + ' ' + std::to_string(forgeNonce)
                + ' ' + std::to_string(value);
            if (verb == "handright" || verb == "handleft")
                command += ' ' + std::to_string(handToken);
            if (!session->sendChat(command))
                return false;
            forgeWaiting = forgeNonce;
            forgeAt = nowMs();
            return true;
        }

        const ESM::Spell* spellRecord(std::string_view id)
        {
            return id.empty() ? nullptr : world().getStore().get<ESM::Spell>().search(ESM::RefId::stringRefId(id));
        }

        bool regular(const std::string& id)
        {
            const auto* spell = spellRecord(id);
            return spell && spell->mData.mType == ESM::Spell::ST_Spell;
        }

        bool known(const std::string& id)
        {
            auto actor = player();
            const auto* spell = spellRecord(id);
            return spell && !actor.isEmpty() && actor.getClass().getCreatureStats(actor).getSpells().hasSpell(spell);
        }

        bool usableHand(const std::string& id) { return regular(id) && known(id); }

        bool usableSecondary(const std::string& id)
        {
            const auto* spell = spellRecord(id);
            return spell && known(id) && std::any_of(spell->mEffects.mList.begin(), spell->mEffects.mList.end(),
                [](const auto& effect) { return effect.mData.mRange == ESM::RT_Target; });
        }

        int spellChance(const std::string& id)
        {
            if (!usableHand(id))
                return 0;
            return std::clamp(static_cast<int>(MWMechanics::getSpellSuccessChance(spellRecord(id), player())), 0, 100);
        }

        std::string spellName(const std::string& id)
        {
            if (const auto* spell = spellRecord(id))
                return spell->mName;
            return id.empty() ? "—" : id;
        }

        std::string selectedBookId(int classId, int nodeId)
        {
            if (!Policy::canSelectBook(state, classId, nodeId, pending()))
                return {};
            const auto id = Policy::rankedCastId(classId, nodeId, level(classId, nodeId));
            return usableHand(id) ? id : std::string{};
        }

        bool selectKnownBookSpell(int classId, int nodeId)
        {
            const auto id = selectedBookId(classId, nodeId);
            if (id.empty())
                return false;
            auto actor = player();
            if (actor.getClass().hasInventoryStore(actor))
            {
                auto& inventory = actor.getClass().getInventoryStore(actor);
                inventory.setSelectedEnchantItem(inventory.end());
            }
            const auto ref = ESM::RefId::stringRefId(id);
            actor.getClass().getCreatureStats(actor).getSpells().setSelectedSpell(ref);
            windowManager().setSelectedSpell(ref, spellChance(id));
            session->selectSpell(id);
            return true;
        }

        std::string masteryDetails(int classId, int rank)
        {
            const auto id = Policy::masterySpellId(classId, rank);
            return id.empty() ? "Не изучено." : spellName(id);
        }

        bool handsReady() { return state.ready && current.ready && current.handEnabled && Policy::weaving(state); }
        bool secondaryReady() { return state.current == 2 && handsReady() && current.enabled; }

        // GUI layout, paging and actions from the native BTW desktop client.
        std::string currentRankText(int c,int n,int rank){
         if(rank==0)return "Не изучено.";
         if(c<1||c>9||n<1||n>Catalog::skillCounts[c-1]||rank<1||rank>Catalog::skillMaxLevels[c-1][n-1])return "Нет данных.";
         const auto* v=Catalog::skillRankText[c-1][n-1][rank-1];return *v?v:"Нет данных об эффектах этого ранга.";
        }

        struct Command{int kind,a=0,b=0;};std::deque<Command> commands;
        std::string escaped(const std::string&s){std::string o;for(char c:s){o+=c;if(c=='#')o+='#';}return o;}
        struct UI {
         MyGUI::Window* root=nullptr,*forge=nullptr;MyGUI::TextBox*leftHud=nullptr;MyGUI::TextBox* info=nullptr,*status=nullptr,*points=nullptr,*forgeInfo=nullptr;MyGUI::Button*learn=nullptr,*use=nullptr;
         std::array<MyGUI::Button*,31> nodes{};
         std::array<MyGUI::ImageBox*,31> icons{},frames{};
         std::array<MyGUI::TextBox*,31> rankLabels{};
         std::array<MyGUI::Button*,6> hands{},spells{};
         std::array<MyGUI::Button*,2> handTargets{},handClear{},handNav{},spellNav{};
         MyGUI::TextBox *secondaryInfo=nullptr,*forgeHint=nullptr;
         MyGUI::ImageBox* masteryIcon=nullptr,*masteryFrame=nullptr;
         MyGUI::Button* mastery=nullptr,*masteryLabel=nullptr,*section=nullptr,*prev=nullptr,*nextPage=nullptr;
         MyGUI::TextBox* classLabel=nullptr,*pageLabel=nullptr;
         int page=0,pageSize=1;
         bool commonTab=false,shown=false,forgeShown=false,returnFromForge=false,compactStatus=false;
         uint64_t rendered=0,hudAt=0;
         std::set<std::string> badTextures;
         std::map<MyGUI::ImageBox*,std::string> currentTextures;
         std::string shownDetails;
         void click(MyGUI::Widget*w){if(auto*c=w->getUserData<Command>(false))if(commands.size()<64)commands.push_back(*c);}
         template<class Text>
         void close(MyGUI::Window* window, Text)
         {
          commands.push_back({window == forge ? 102 : 101});
         }
         template<class Text>
         void bindClose(MyGUI::delegates::MultiDelegate<MyGUI::Window*, Text>& event)
         {
          event += MyGUI::newDelegate(this, &UI::close<Text>);
         }
         template<template<class, class> class EventPair, class Obsolete, class Text>
         void bindClose(EventPair<Obsolete, MyGUI::delegates::MultiDelegate<MyGUI::Window*, Text>>& event)
         {
          event += MyGUI::newDelegate(this, &UI::close<Text>);
         }
         MyGUI::Button* button(MyGUI::Widget*p,const std::string&s,int x,int y,int w,int h,Command cmd){auto*b=p->createWidget<MyGUI::Button>("MW_Button",x,y,w,h,MyGUI::Align::Default);b->setCaption(s);b->setUserData(cmd);b->eventMouseButtonClick+=MyGUI::newDelegate(this,&UI::click);return b;}
         MyGUI::TextBox* label(MyGUI::Widget*p,int x,int y,int w,int h){auto*t=p->createWidget<MyGUI::TextBox>("NormalText",x,y,w,h,MyGUI::Align::Default);t->setTextAlign(MyGUI::Align::Left|MyGUI::Align::Top);t->setNeedMouseFocus(false);t->setTextColour(MyGUI::Colour(1.f,1.f,1.f));return t;}
         MyGUI::ImageBox* icon(MyGUI::Widget*p,int x,int y,int w,int h){
          auto*i=p->createWidget<MyGUI::ImageBox>("ImageBox",x,y,w,h,MyGUI::Align::Default);
          i->setNeedMouseFocus(false);i->setNeedKeyFocus(false);return i;
         }
         static std::string framePath(const char* name){return std::string("textures/btw100/btw_skills/")+name;}
         std::string iconPath(const std::string& section,const std::string& key){
          const auto path=config.get<std::string>(section+"."+key,{});
          if(resourceExists(path))return path;
          if(path.starts_with("textures/"))return "textures/btw100/"+path.substr(9);
          return {};
         }
         bool image(MyGUI::ImageBox*i,const std::string&path){
          if(path.empty()||badTextures.count(path)){i->setVisible(false);return false;}
          auto it=currentTextures.find(i);
          if(it!=currentTextures.end()&&it->second==path){i->setVisible(true);return true;}
          // Missing custom art must not make an otherwise available node invisible.
          if(!resourceExists(path)){badTextures.insert(path);i->setVisible(false);return false;}
          try{i->setImageTexture(path);currentTextures[i]=path;i->setVisible(true);return true;}
          catch(const std::exception&){badTextures.insert(path);i->setVisible(false);return false;}
         }
         MyGUI::Window* window(const std::string& name)
         {
          const auto view = MyGUI::RenderManager::getInstance().getViewSize();
          if (view.width < 308 || view.height < 204)
           return nullptr;
          auto* widget = MyGUI::Gui::getInstance().createWidget<MyGUI::Window>(
              "MW_DialogNoTransp", 0, 0, view.width, view.height, MyGUI::Align::Default, "Windows", name);
          bindClose(widget->eventWindowButtonPressed);
          widget->setVisible(false);
          return widget;
         }
         void create(){
          if(root)return;
          root=window("BTWSkillsAndroid");
          if(!root)return;
          const auto rect=root->getClientCoord();
          const int w=rect.width,h=rect.height;
          const auto l=MobileLayout32::calculate(w,h);
          const int pad=l.pad,bh=l.bh,left=l.left,rx=l.rx,rw=l.rw,gridTop=l.gridTop,gridBottom=l.gridBottom;
          compactStatus=l.compact;
          const int navWidth=l.nav;
          button(root,"‹",pad,pad,navWidth,bh,{15,-1});
          classLabel=label(root,navWidth+2*pad,pad,left-2*navWidth-4*pad,bh);
          classLabel->setTextAlign(MyGUI::Align::Center);
          button(root,"›",left-navWidth-pad,pad,navWidth,bh,{15,1});
          section=button(root,"Общие",rx,pad,rw,bh,{16});
          points=label(root,rx,2*pad+bh,rw,bh);
          mastery=button(root,"",pad,l.masterY,l.master,l.master,{3});
          masteryIcon=icon(mastery,3,3,l.master-6,l.master-6);
          masteryFrame=icon(mastery,0,0,l.master,l.master);
          masteryLabel=button(root,"Мастерство",l.master+2*pad,l.masterY,left-l.master-3*pad,l.master,{3});
          masteryLabel->setFontHeight(std::clamp(bh/2,12,20));
          const int cols=l.cols,cellW=l.cellW,cellH=l.cellH;
          pageSize=l.pageSize;
          const int tile=l.tile;
          for(int i=0;i<pageSize;++i){
           const int x=pad+(i%cols)*cellW+(cellW-tile)/2,y=gridTop+(i/cols)*cellH+(cellH-tile)/2;
           nodes[i]=button(root,"",x,y,tile,tile,{});
           icons[i]=icon(nodes[i],3,3,tile-6,tile-6);
           frames[i]=icon(nodes[i],0,0,tile,tile);
           if(tile>=36){rankLabels[i]=label(nodes[i],0,tile-17,tile-2,15);rankLabels[i]->setTextAlign(MyGUI::Align::Right|MyGUI::Align::VCenter);rankLabels[i]->setFontHeight(12);rankLabels[i]->setTextShadow(true);rankLabels[i]->setTextShadowColour(MyGUI::Colour(0.f,0.f,0.f));}
          }
          prev=button(root,"‹",pad,gridBottom,navWidth,bh,{17,-1});
          nextPage=button(root,"›",left-navWidth-pad,gridBottom,navWidth,bh,{17,1});
          pageLabel=label(root,navWidth+2*pad,gridBottom,left-2*navWidth-4*pad,bh);
          pageLabel->setTextAlign(MyGUI::Align::Center);
          auto*edit=root->createWidget<MyGUI::EditBox>("MW_TextBoxEdit",rx,l.detailTop,rw,
              std::max(8,gridBottom-l.detailTop-(compactStatus?0:bh)-pad),MyGUI::Align::Default);
          edit->setEditReadOnly(true);edit->setNeedKeyFocus(false);edit->setEditMultiLine(true);edit->setEditWordWrap(true);info=edit;
          status=label(root,rx,gridBottom-bh,rw,bh);status->setVisible(!compactStatus);
          learn=button(root,"Изучить",rx,gridBottom,rw,bh,{5});
          use=button(root,"Применить",rx,h-bh-pad,rw,bh,{6});
          const int footerW=(left-4*pad)/3;
          button(root,"Очко",pad,h-bh-pad,footerW,bh,{7});
          button(root,"Сброс",2*pad+footerW,h-bh-pad,footerW,bh,{8});
          button(root,"Закрыть",3*pad+2*footerW,h-bh-pad,footerW,bh,{101});
         }
         void createForge(){
          if(forge)return;forge=window("BTWSpellforgeAndroid");if(!forge)return;
          const int w=forge->getClientCoord().width,h=forge->getClientCoord().height,pad=4,gap=3;
          const int row=std::clamp((h-2*pad-9*gap)/10,13,34),step=row+gap,half=(w-3*pad)/2,right=2*pad+half,col=(half-gap)/2;
          auto* profileView=forge->createWidget<MyGUI::EditBox>("MW_TextBoxEdit",pad,pad,w-2*pad,2*row+gap,MyGUI::Align::Default);
          profileView->setEditReadOnly(true);profileView->setNeedKeyFocus(false);profileView->setEditMultiLine(true);profileView->setEditWordWrap(true);forgeInfo=profileView;
          handTargets[0]=button(forge,"Правая",pad,pad+2*step,col,row,{20,0});handTargets[1]=button(forge,"Левая",pad+col+gap,pad+2*step,col,row,{20,1});
          handClear[0]=button(forge,"Сброс П",pad,pad+3*step,col,row,{21,0});handClear[1]=button(forge,"Сброс Л",pad+col+gap,pad+3*step,col,row,{21,1});
          secondaryInfo=label(forge,right,pad+2*step,half,2*row+gap);if(secondaryInfo->getSubWidgetText())secondaryInfo->getSubWidgetText()->setWordWrap(true);
          for(int i=0;i<6;++i){const int y=pad+(4+i/2)*step;hands[i]=button(forge,"",pad+(i%2)*(col+gap),y,col,row,{22,i});spells[i]=button(forge,"",right+(i%2)*(col+gap),y,col,row,{24,i});}
          handNav[0]=button(forge,"‹",pad,pad+7*step,col,row,{23,-1});handNav[1]=button(forge,"›",pad+col+gap,pad+7*step,col,row,{23,1});
          spellNav[0]=button(forge,"‹",right,pad+7*step,col,row,{25,-1});spellNav[1]=button(forge,"›",right+col+gap,pad+7*step,col,row,{25,1});
          forgeHint=label(forge,pad,pad+8*step,w-2*pad,std::max(1,h-(pad+8*step)-row-2*pad));if(forgeHint->getSubWidgetText())forgeHint->getSubWidgetText()->setWordWrap(true);
          button(forge,"Назад / закрыть",pad,h-row-pad,w-2*pad,row,{102});
         }
         void refreshDimensions(bool skill){auto* w=skill?root:forge;if(!w)return;const auto v=MyGUI::RenderManager::getInstance().getViewSize();if(w->getWidth()==v.width&&w->getHeight()==v.height)return;
          showWindow(w,false);MyGUI::Gui::getInstance().destroyWidget(w);
          if(skill){root=nullptr;nodes.fill(nullptr);icons.fill(nullptr);frames.fill(nullptr);rankLabels.fill(nullptr);currentTextures.clear();shownDetails.clear();}
          else{forge=nullptr;hands.fill(nullptr);spells.fill(nullptr);handTargets.fill(nullptr);handClear.fill(nullptr);handNav.fill(nullptr);spellNav.fill(nullptr);secondaryInfo=forgeHint=forgeInfo=nullptr;}
         }
         void show(bool yes){if(yes){refreshDimensions(true);create();if(root&&forgeShown)showForge(false);}shown=yes&&root;if(root)showWindow(root,shown);rendered=0;}
         void showForge(bool yes){if(yes){refreshDimensions(false);createForge();if(forge){if(!forgeShown)returnFromForge=shown;if(shown)show(false);}else returnFromForge=false;}else returnFromForge=false;forgeShown=yes&&forge;if(forge)showWindow(forge,forgeShown);rendered=0;}
         void closeForge(){const bool back=returnFromForge;showForge(false);if(back)show(true);}
         void hud(){
          if(!inWorld()||!loggedIn()||!current.ready||!current.handEnabled||current.left.empty()||windowsOpen()||MWBase::Environment::get().getWindowManager()->isGuiMode()){if(leftHud)leftHud->setVisible(false);return;}
          // Do not look up ESM spells every rendered frame. Cheap visibility changes
          // still hide instantly; spell validity/name/chance are refreshed at 10 Hz.
          const auto now=nowMs();if(now-hudAt<100)return;hudAt=now;
          auto p=player();if(p.isEmpty()||p.getClass().getCreatureStats(p).isDead()||!usableHand(current.left)){if(leftHud)leftHud->setVisible(false);return;}
          const auto view=MyGUI::RenderManager::getInstance().getViewSize();if(!leftHud){leftHud=MyGUI::Gui::getInstance().createWidget<MyGUI::TextBox>("NormalText",18,view.height-92,std::max(1,std::min(380,view.width-36)),28,MyGUI::Align::Default,"HUD","BTWLeftHandHud");leftHud->setNeedMouseFocus(false);leftHud->setNeedKeyFocus(false);leftHud->setTextColour(MyGUI::Colour(.65f,.82f,1.f));}leftHud->setCoord(18,view.height-92,std::max(1,std::min(380,view.width-36)),28);leftHud->setCaption(escaped("Левая: "+spellName(current.left)+" — "+std::to_string(spellChance(current.left))+"%"));leftHud->setVisible(true);
         }
         void selectPage(int delta){
          const auto m=Policy::menuNodes(state,selectedClass,commonTab);page=std::clamp(page+delta,0,m.pages(pageSize)-1);
          if(commonTab)selectedCommon=m.first(page,pageSize);else selectedNode=std::max(0,m.first(page,pageSize));
         }
         void renderSkills(){
          const int cls=selectedClass-1;
          const auto m=Policy::menuNodes(state,selectedClass,commonTab);const int count=m.count,pages=m.pages(pageSize);
          page=std::clamp(page,0,pages-1);
          if(commonTab){if(m.pageOf(selectedCommon,pageSize)!=page)selectedCommon=m.first(page,pageSize);}
          else if(selectedNode!=0&&m.pageOf(selectedNode,pageSize)!=page)selectedNode=std::max(0,m.first(page,pageSize));
          points->setCaption("Очки: "+std::to_string(state.points));
          classLabel->setCaption(commonTab?"Общие навыки":Policy::classes[cls]);
          section->setCaption(commonTab?"Класс":"Общие");
          mastery->setVisible(!commonTab);masteryLabel->setVisible(!commonTab);
          if(!commonTab){
           masteryLabel->setCaption("Мастерство\n"+std::to_string(state.mastery[cls])+"/10");
           mastery->setCaption(image(masteryIcon,iconPath("Mastery",std::to_string(selectedClass)))?"":"М");
           image(masteryFrame,framePath(selectedNode==0?"square_selected.png":"square.png"));
          }
          pageLabel->setCaption(std::to_string(page+1)+" / "+std::to_string(pages));
          prev->setEnabled(page>0);nextPage->setEnabled(page+1<pages);
          for(int i=0;i<pageSize;++i){
           const int index=page*pageSize+i;
           nodes[i]->setVisible(index<count);
           if(index>=count)continue;
           const int n=m.ids[index],rank=commonTab?state.common[n]:level(selectedClass,n);
           const bool picked=commonTab?selectedCommon==n:selectedNode==n;
           nodes[i]->setUserData(Command{commonTab?4:2,n});
           nodes[i]->setStateSelected(picked);
           nodes[i]->setAlpha(!commonTab&&Catalog::skillDisabled[cls][n-1]?.4f:rank>0?1.f:.72f);
           nodes[i]->setUserString("ToolTipType","Text");
           nodes[i]->setUserString("ToolTipText",escaped(std::string(commonTab?Policy::commonNames[n]:Catalog::skillNames[cls][n-1])+" "+std::to_string(rank)));
           if(rankLabels[i]){
            rankLabels[i]->setCaption(commonTab&&n==3?std::to_string(rank):std::to_string(rank)+"/"+std::to_string(commonTab?Policy::commonMax[n]:Catalog::skillMaxLevels[cls][n-1]));
            const int max=commonTab?Policy::commonMax[n]:Catalog::skillMaxLevels[cls][n-1];
            rankLabels[i]->setTextColour(max>0&&rank>=max?MyGUI::Colour(1.f,.83f,.47f):MyGUI::Colour(1.f,1.f,1.f));
           }
           const bool haveIcon=image(icons[i],commonTab?iconPath("CommonIcons",std::to_string(n+1)):iconPath("Icons",std::to_string(selectedClass)+"_"+std::to_string(n)));
           nodes[i]->setCaption(haveIcon?"":std::to_string(commonTab?n+1:n));
           image(frames[i],framePath(picked?"square_selected.png":"square.png"));
          }
          std::string d;
          bool canLearn=false,canUse=false,canWeave=false,canBook=false,showChooser=false,showBook=false;
          const bool commonSelected=commonTab&&count&&selectedCommon>=0&&selectedCommon<9&&state.commonAvailable[selectedCommon];
          if(commonSelected){
           const int n=selectedCommon;
           const char* descriptions[]={"Увеличивает число лотов на аукционе. Ранги покупаются за Дрейки.","Увеличивает размер дома игрока.","","Мировой знак. Изменяется в игровом мире.","Полностью избегает входящего урона оружия и магии: I — 3%, X — 40%.","На III уровне автоматически выбирает сильнейший тип удара для оружия.","Шанс выпадения сфер: +5 п. п. за ранг.","Шанс выпадения свитков и обрывков: +2 п. п. за ранг.","Увеличивает число одновременно действующих зелий (до 4). Для Алхимика действует Высшая алхимия."};
           d=std::string(Policy::commonNames[n])+"\n"+descriptions[n];
           const int rank=state.common[n];
           if(n==3){
            if(!state.signDescription.empty())d+="\n"+state.signDescription;
           }else{
            d+="\nРанг: "+std::to_string(rank)+"/"+std::to_string(Policy::commonMax[n]);
            if(n==0){
             static constexpr int lots[]={1,3,4,5,6,7,8,9,9,11,12};
             d+="\nСейчас: "+std::to_string(lots[rank])+" лотов.";
             if(rank<Policy::commonMax[n])d+="\nСледующий: "+std::to_string(lots[rank+1])+" лотов.\nДрейков: "+std::to_string(state.commonCost[n][0])+" / "+std::to_string(state.resources[0]);
            }else if(rank<Policy::commonMax[n])d+="\nЦена: 1 очко навыка.";
            if(n==4){
             auto chance=[](int level){return level?300u+(unsigned)((level-1)*3700+4)/9u:0u;};
             auto showChance=[&](int lv){auto v=chance(lv);return std::to_string(v/100)+","+std::string(v%100<10?"0":"")+std::to_string(v%100)+"%";};
             d+="\nСейчас: "+showChance(rank);
             if(rank<10)d+="\nСледующий: "+showChance(rank+1);
            }
           }
           const auto* reason=Policy::commonBlocked(state,n,pending());
           canLearn=!reason;
           if(reason)d+="\n\n"+std::string(reason);
          }else if(commonTab){
           d="Ожидание данных сервера.";
          }else if(selectedNode==0){
           const int rank=state.mastery[cls];
           d=std::string(Policy::masteryNames[cls])+"\nМастерство: "+std::to_string(rank)+"/10";
           d+="\n\nСейчас ("+std::to_string(rank)+")\n"+masteryDetails(selectedClass,rank);
           if(rank<10){
            d+="\n\nСледующий ("+std::to_string(rank+1)+")\n"+masteryDetails(selectedClass,rank+1);
            d+="\nЦена: 1 очко навыка.";
           }
           const auto* reason=Policy::masteryBlocked(state,selectedClass,pending());
           canLearn=!reason;if(reason)d+="\n\n"+std::string(reason);
          }else{
           const int n=std::clamp(selectedNode,1,Catalog::skillCounts[cls])-1;
           const int rank=level(selectedClass,n+1),max=Catalog::skillMaxLevels[cls][n];
           Btw142Node node{};
           const bool fromModule=Core::skillNode(selectedClass,n+1,node);
           d=std::string(fromModule?node.name:Catalog::skillNames[cls][n])+"\nРанг: "+std::to_string(rank)+"/"+std::to_string(fromModule?node.maxRank:max)+"\n"+(fromModule?node.description:Catalog::skillDescriptions[cls][n]);
           d+="\n\nСейчас ("+std::to_string(rank)+")\n"+currentRankText(selectedClass,n+1,rank);
           if(rank<max){
            d+="\n\nСледующий ("+std::to_string(rank+1)+")\n"+currentRankText(selectedClass,n+1,rank+1);
            d+="\nЦена: "+std::to_string(Catalog::skillPointCosts[cls][n])+" очк.";
           }
           const auto* reason=Policy::blocked(state,selectedClass,n+1,pending());
           canLearn=!reason;
           if(reason)d+="\n\n"+std::string(reason);
           showChooser=Policy::weavingNode(selectedClass,n+1);showBook=Catalog::skillBookCast[cls][n]&&!showChooser;
           canWeave=!pending()&&state.status!=27&&selectedClass==state.current&&showChooser&&handsReady();
           canBook=!canWeave&&Policy::canSelectBook(state,selectedClass,n+1,pending())&&!selectedBookId(selectedClass,n+1).empty();
           if(showChooser)d+="\n\nНазначение рук открывается при V ранге и 5-м уровне персонажа.";
           else if(showBook){d+="\n\nПрименение из книги заклинаний.";if(!canBook&&Policy::canSelectBook(state,selectedClass,n+1,pending()))d+="\nОжидание записи из книги заклинаний.";}
           canUse=canWeave||canBook||Policy::canActivate(state,selectedClass,selectedNode,pending());
          }
          if(compactStatus&&pending())d="Ожидание ответа…\n\n"+d;
          if(d!=shownDetails){info->setCaption(escaped(d));shownDetails=std::move(d);}
          learn->setEnabled(canLearn);use->setEnabled(canUse);
          use->setCaption(showChooser?"Руки":(canBook||(showBook&&!canUse)?"Выбрать":"Применить"));
          status->setCaption(pending()?"Ответ сервера…":state.ready?Policy::statusNames[state.status]:"Синхронизация…");
         }
         void renderForge(){
          const bool ready=state.ready&&current.ready,busy=forgeBusy(),handReady=handsReady(),secondReady=secondaryReady();
          std::string summary;
          if(!ready)summary="Синхронизация с сервером…";
          else{
           summary=std::string("Кузница: ")+(current.enabled?"модификаторы активны":"модификаторы не открыты")+"\n";
           summary+="Основное: "+spellName(current.primary)+"\n";
           if(handReady)summary+="Правая: "+spellName(current.right)+" "+std::to_string(spellChance(current.right))+"% | Левая: "+spellName(current.left)+" "+std::to_string(spellChance(current.left))+"%\n";
           summary+="Снаряды "+std::to_string(current.projectiles)+"/"+std::to_string(current.maxProjectiles)+"; разброс "+std::to_string(current.spread)+"; скорость "+std::to_string(current.speed)+"%; темп "+std::to_string(current.castSpeed)+"%; рикошет/разветвление/цепь "+std::to_string(current.ricochet)+"/"+std::to_string(current.split)+"/"+std::to_string(current.chain)+"; наведение "+std::string(current.homing?"да":"нет")+"; сверху "+std::string(current.dropTop?"да":"нет");
          }
          const auto caption=escaped(summary);if(forgeInfo->getCaption()!=MyGUI::UString(caption))forgeInfo->setCaption(caption);
          secondaryInfo->setCaption(escaped(secondReady?"Второе заклинание: "+spellName(current.secondary):"Второе заклинание — Волшебник, сплетение V и персонаж ур. 5."));
          int validHands=0,validSecondary=0;
          for(int i=0;i<2;++i){handTargets[i]->setStateSelected(handTarget==i);handTargets[i]->setEnabled(!busy&&handReady);handClear[i]->setEnabled(!busy&&handReady&&!(i?current.left:current.right).empty());}
          for(int i=0;i<6;++i){
           // Check the live spell store only for this visible page. Do not discard a
           // pending record or auto-request every huge spellbook page over the network.
           const bool handValid=Policy::choiceAvailable(handIds,handPage,handPages,i,handReady,usableHand);
           const bool spellValid=Policy::choiceAvailable(spellIds,spellPage,spellPages,i,secondReady,usableSecondary);
           validHands+=handValid;validSecondary+=spellValid;
           hands[i]->setCaption(handValid?escaped(spellName(handIds[i])):"—");hands[i]->setEnabled(!busy&&handValid);
           spells[i]->setCaption(spellValid?escaped(spellName(spellIds[i])):"—");spells[i]->setEnabled(!busy&&spellValid);
          }
          const std::string hp=std::to_string(handPage+1)+"/"+std::to_string(handPages),sp=std::to_string(spellPage+1)+"/"+std::to_string(spellPages);
          handNav[0]->setCaption("‹ "+hp);handNav[1]->setCaption(hp+" ›");handNav[0]->setEnabled(!busy&&handReady&&handPage>0);handNav[1]->setEnabled(!busy&&handReady&&handPage+1<handPages);
          spellNav[0]->setCaption("‹ "+sp);spellNav[1]->setCaption(sp+" ›");spellNav[0]->setEnabled(!busy&&secondReady&&spellPage>0);spellNav[1]->setEnabled(!busy&&secondReady&&spellPage+1<spellPages);
          std::string hint;
          if(busy||!ready)hint="Синхронизация с сервером…";else if(forgeStatus==2)hint="Выбор устарел; выберите запись ещё раз.";else if(forgeStatus==3)hint="Действие ещё недоступно.";else if(forgeStatus==9)hint="Сервер не сохранил изменение.";
          else if(!handReady)hint="Руки открываются для Волшебника/Алхимика: сплетение V, персонаж ур. 5.";
          else if(!validHands||(secondReady&&!validSecondary))hint="Не на каждой странице есть подходящие заклинания. Перейдите дальше.";
          else hint=handTarget?"Выбранная рука: левая.":"Выбранная рука: правая.";
          forgeHint->setCaption(escaped(hint));
         }
         void render(){hud();if(!shown&&!forgeShown)return;if(root&&shown&&!root->getVisible())shown=false;if(forge&&forgeShown&&!forge->getVisible()){forgeShown=false;returnFromForge=false;}if(shown){refreshDimensions(true);if(!root){create();shown=root!=nullptr;if(shown)showWindow(root,true);rendered=0;}}if(forgeShown){refreshDimensions(false);if(!forge){createForge();forgeShown=forge!=nullptr;if(forgeShown)showWindow(forge,true);rendered=0;}}if(nowMs()-rendered<200)return;rendered=nowMs();if(shown)renderSkills();if(forgeShown)renderForge();}
         void destroy(){if(leftHud){MyGUI::Gui::getInstance().destroyWidget(leftHud);leftHud=nullptr;}if(root){showWindow(root,false);MyGUI::Gui::getInstance().destroyWidget(root);}if(forge){showWindow(forge,false);MyGUI::Gui::getInstance().destroyWidget(forge);}root=forge=nullptr;rankLabels.fill(nullptr);shown=forgeShown=returnFromForge=false;page=0;commonTab=false;shownDetails.clear();badTextures.clear();currentTextures.clear();}
        }ui;
        void applyCommand(Command c){switch(c.kind){case 1:selectedClass=std::clamp(c.a,1,9);selectedNode=1;selectedCommon=-1;ui.page=0;break;case 2:selectedNode=c.a;selectedCommon=-1;break;case 3:selectedNode=0;selectedCommon=-1;break;case 4:selectedCommon=c.a;break;case 5:
         if(!state.ready||pending()||state.status==27)break;
         if(ui.commonTab){if(!Policy::commonBlocked(state,selectedCommon,pending()))request(BTW142_COMMON_LEARN,selectedCommon+1);}
         else if(selectedNode==0){if(!Policy::masteryBlocked(state,selectedClass,pending()))request(BTW142_MASTERY,selectedClass);}
         else if(!Policy::blocked(state,selectedClass,selectedNode,pending()))request(BTW142_LEARN,selectedClass,selectedNode);
         break;
         case 6:
         if(ui.commonTab||!state.ready||pending()||state.status==27||selectedClass!=state.current)break;
         if(Policy::weavingNode(selectedClass,selectedNode)&&handsReady()){ui.showForge(true);forgeRequest("sync");}
         else if(selectKnownBookSpell(selectedClass,selectedNode)){ui.show(false);ui.showForge(false);}
         else if(Policy::canActivate(state,selectedClass,selectedNode,pending()))request(BTW142_ACTIVATE,selectedClass,selectedNode);
         break;
         case 7:if(state.ready&&!pending()&&state.status!=27)request(BTW142_POINT);break;
         case 8:if(state.ready&&!pending()&&state.status!=27&&state.current)request(BTW142_RESET,state.current);break;case 15:selectedClass=(selectedClass+8+c.a)%9+1;selectedNode=1;selectedCommon=-1;ui.commonTab=false;ui.page=0;break;
         case 16:ui.commonTab=!ui.commonTab;selectedNode=1;selectedCommon=-1;ui.page=0;break;
         case 17:ui.selectPage(c.a);break;
         case 20:if(handsReady()&&!forgeBusy()&&c.a>=0&&c.a<=1)handTarget=c.a;break;
         case 21:if(handsReady()&&c.a>=0&&c.a<=1)forgeRequest(c.a?"handleft":"handright",0);break;
         case 22:if(Policy::choiceAvailable(handIds,handPage,handPages,c.a,handsReady(),usableHand))forgeRequest(handTarget?"handleft":"handright",Policy::choiceIndex(handPage,handPages,c.a));break;
         case 23:if(handsReady()&&handPage+c.a>=0&&handPage+c.a<handPages)forgeRequest("handpage",handPage+c.a);break;
         case 24:if(Policy::choiceAvailable(spellIds,spellPage,spellPages,c.a,secondaryReady(),usableSecondary))forgeRequest("secondary",Policy::choiceIndex(spellPage,spellPages,c.a));break;
         case 25:if(secondaryReady()&&spellPage+c.a>=0&&spellPage+c.a<spellPages)forgeRequest("spellpage",spellPage+c.a);break;
         case 101:ui.show(false);break;case 102:ui.closeForge();break;}ui.rendered=0;}

        void readSkills()
        {
            Btw142State inbound{};
            if (!Core::skillSnapshot(inbound) || (pending() && waiting != inbound.nonce))
                return;
            if (!state.ready && inbound.current)
                selectedClass = inbound.current;
            state.ready = true;
            state.nonce = inbound.nonce;
            state.status = inbound.status;
            state.current = inbound.current;
            state.points = inbound.points;
            state.revision = inbound.revision;
            state.signDescription = inbound.sign;
            state.tradePay = inbound.tradePay;
            std::copy_n(inbound.common, state.common.size(), state.common.begin());
            std::copy_n(inbound.mastery, state.mastery.size(), state.mastery.begin());
            std::copy_n(inbound.active, state.activeMasks.size(), state.activeMasks.begin());
            std::copy_n(inbound.resources, state.resources.size(), state.resources.begin());
            state.commonAvailable.fill(true);
            for (std::size_t cls = 0; cls < state.levels.size(); ++cls)
                std::copy_n(inbound.rank[cls], state.levels[cls].size(), state.levels[cls].begin());
            for (std::size_t index = 0; index < state.commonCost.size(); ++index)
                std::copy_n(inbound.commonCost[index], state.commonCost[index].size(), state.commonCost[index].begin());
            if (waiting == inbound.nonce)
                waiting = 0;
        }

        void readForge()
        {
            Policy::ForgeState inbound;
            if (!Policy::readForge(read, inbound) || (forgeBusy() && forgeWaiting != inbound.nonce))
                return;
            forge = std::move(inbound);
            if (forgeWaiting == forge.nonce)
                forgeWaiting = 0;
        }
    }

    void initialize(Session& connection, const std::filesystem::path& configDirectory)
    {
        session = &connection;
        config.clear();
        const auto ini = configDirectory / "BTWCore.ini";
        if (std::filesystem::is_regular_file(ini))
            boost::property_tree::read_ini(*Files::openContentFileStream(ini), config);
    }

    bool toggle(Page page)
    {
        if (!Core::skillsAvailable() || !loggedIn() || !inWorld()
            || (windowManager().isGuiMode() && windowManager().getMode() != MWGui::GM_BtwSkills))
            return false;
        if (page == Page::Skills)
        {
            ui.show(!ui.shown);
            if (ui.shown)
                request(BTW142_SYNC);
        }
        else if (ui.forgeShown)
            ui.closeForge();
        else
        {
            ui.showForge(true);
            if (ui.forgeShown)
                forgeRequest("sync");
        }
        return true;
    }

    void frame()
    {
        if (!loggedIn() || (!windowManager().containsMode(MWGui::GM_BtwSkills) && (ui.shown || ui.forgeShown)))
        {
            ui.show(false);
            ui.showForge(false);
            commands.clear();
        }
        if (!loggedIn())
        {
            state = {};
            forge = {};
            waiting = 0;
            forgeWaiting = 0;
            ui.hud();
            return;
        }
        const auto now = nowMs();
        if (now - lastPoll >= 200)
        {
            lastPoll = now;
            readSkills();
            readForge();
        }
        while (!commands.empty())
        {
            const auto command = commands.front();
            commands.pop_front();
            applyCommand(command);
        }
        ui.render();
    }

    void shutdown()
    {
        if (!session)
            return;
        ui.destroy();
        commands.clear();
        state = {};
        forge = {};
        config.clear();
        session = nullptr;
    }
}
