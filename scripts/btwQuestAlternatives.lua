-- Reviewed 0.7.3 continuations only. No rewards, world mutations or polling.
local profile=require('custom.btwQuestAlternativesProfile')
local M={profile=profile}
local function copy(item)
 local out={};for k,v in pairs(item)do out[k]=v end;return out
end
local function key(item)return type(item.quest)=='string'and item.quest:lower()..':'..tostring(item.index)or''end
function M.isRedirect(item)return item and profile.redirects[key(item)]~=nil or false end
-- Expand at the original chronological position, never append an old recovery
-- after newer progress. Original entries are the explanatory notes in the ESP.
function M.expandJournal(journal)
 local out,seen,changed={}, {},false;local i=1
 local entry=enumerations.journal.ENTRY;local index=enumerations.journal.INDEX
 while i<=#journal do
  local item=journal[i];local k=key(item);local rule=profile.redirects[k]
  if not rule then out[#out+1]=item;i=i+1
  elseif seen[k]then changed=true;i=i+1
  else
   seen[k]=true
   local note=item
   if item.type~=entry then note=copy(item);note.type=entry;note.actorRefId=note.actorRefId or'player';changed=true end
   out[#out+1]=note
   local a,b=journal[i+1],journal[i+2]
   local function target(v,t)return v and v.type==t and type(v.quest)=='string'and v.quest:lower()==rule.quest and v.index==rule.index end
   if target(a,index)and target(b,entry)then out[#out+1]=a;out[#out+1]=b;i=i+3
   else
    out[#out+1]={quest=rule.quest,index=rule.index,type=index}
    out[#out+1]={quest=rule.quest,index=rule.index,type=entry,actorRefId=item.actorRefId or'player',timestamp=item.timestamp}
    changed=true;i=i+1
   end
  end
 end
 return changed and out or journal,changed
end
-- Existing merged-master placements and original journal success stages.
-- Separate placement IDs disambiguate identical container base records.
local deliveries={
 {id="FakeGem", quest="mg_sabotage", first=10, next=20, legacy="btwcp_fakegem", pay={["misc_fakesoulgem"]=1},
  refs={"390613-0"}},
 {id="LandDeed", quest="hh_replacedocs", first=10, next=20, legacy="btwcp_landdeed", pay={["bk_landdeedfake_hhrd"]=1},
  refs={"391423-0"}},
 {id="ReturnBook", quest="mg_returnbook", first=10, next=20, legacy="btwcp_returnbook", pay={["bookskill_heavy armor3"]=1},
  refs={"215120-0"}},
 {id="Fedrin", quest="tr_m1_fw_atighterfit", first=10, next=20, legacy="btwcp_fedrin", pay={["tr_m1_fw_telynreagent"]=1}, stock={exquisite_skirt_01=2,exquisite_robe_01=1,exquisite_belt_01=2,exquisite_shirt_01=2,exquisite_pants_01=2},
  refs={"583249-0"}},
 {id="PackRats2", quest="tr_m1_pt_packrats", first=50, next=60, legacy="btwcp_packrats2", pay={["tr_m1_q59_pr_disease_meat"]=1},
  refs={"849908-0","849909-0","849951-0"}},
 {id="PackRats3", quest="tr_m1_pt_packrats", first=50, next=60, legacy="btwcp_packrats3", pay={["tr_m1_q59_pr_disease_meat"]=1},
  refs={"849865-0"}},
 {id="Drinks", quest="tr_m1_wil_drink", first=20, next=30, legacy="btwcp_drinks", drinks=true, guards={tr_m1_wil_drink_b=10},
  refs={"921203-0"}},
 {id="Ledger", quest="tr_m1_ht_rathra_q4", first=20, next=30, legacy="btwcp_ledger", pay={["tr_m1_q_forgedminelist"]=1},
  refs={"904302-0"}},
 {id="Shovel", quest="tr_m2_ba_smiler", first=10, next=20, legacy="btwcp_shovel", pay={["tr_m2_q_6_badshovel"]=1}, keep={tr_m2_q_6_goodshovel=1},
  refs={"939405-0"}},
 {id="Dreugh", quest="tr_m3_hi_ilvi1", first=10, next=20, legacy="btwcp_dreugh", pay={["tr_m3_hi_dreughmace"]=1},
  refs={"2037106-0"}},
 {id="Wine", quest="tr_m3_mar_mahmist", first=10, next=25, legacy="btwcp_wine", pay={["tr_m3_mahmist_wine"]=6}, keep={t_rga_drink_winesutchtalan_01=5},
  refs={"1993499-0"}},
 {id="Report", quest="tr_m3_oth_alvana", first=10, next=15, legacy="btwcp_report", pay={["tr_m3_q_oth_alvana_report"]=1}, keep={tr_m3_q_oth_original_report=1},
  refs={"2150251-0"}},
 {id="Skull", quest="tr_m4_and_incthreat", first=70, next=nil, legacy="btwcp_skull", pay={["tr_m4_and_incthreat_skull"]=1}, stay=true, compat="tr_m4_and_incthreat_skulldrawer", prompt="Череп подложен. Сообщите Ковану Давети.",
  refs={"1274165-0"}},
 {id="Potion", quest="tr_m4_and_alchemists_1", first=20, next=40, legacy="btwcp_potion", pay={["tr_m4_and_nevusapotion"]=1}, guards={tr_m4_and_alchemists_2=50,tr_m4_and_alchemists_3=10,tr_m4_and_alchemists_6=25},
  refs={"1467196-0"}},
 {id="LetterGold", quest="tr_m4_and_alchemists_3", first=70, next=76, legacy="btwcp_lettergold", pay={["tr_m4_ando_nevusaletter"]=1,["gold_001"]=400}, guards={tr_m4_and_alchemists_4=50,tr_m4_and_alchemists_5=100},
  refs={"1449043-0"}},
 {id="Debt", quest="tr_m4_bd_redorandebt", first=20, next=21, legacy="btwcp_debt", pay={["gold_001"]=250},
  refs={"1429577-0"}},
 {id="Weights", quest="tr_m7_eec_narsis3", first=10, next=nil, legacy="btwcp_weights", pay={["tr_m7_eec_fakeweight_01"]=1,["tr_m7_eec_fakeweight_02"]=1,["tr_m7_eec_fakeweight_03"]=1,["tr_m7_eec_fakeweight_04"]=1}, stay=true, keep={t_de_weight_01=1,t_de_weight_02=1,t_de_weight_03=1,t_de_weight_04=1}, compat="tr_m7_eec_narsis3_weightsplace", prompt="Гири заменены. Отнесите оригиналы Рогатусу Ципию.",
  refs={"1778729-0"}},
 {id="PaySlip", quest="tr_m7_hh_alvynu_2", first=40, next=50, legacy="btwcp_payslip", pay={["tr_m7_hh_alvynu2_forgedslip"]=1},
  refs={"1789699-0"}},
 {id="Hammer", quest="tr_m7_oth_hh_6", first=30, next=50, legacy="btwcp_hammer", pay={["tr_m7_iuval_coronati_hammer"]=1},
  refs={"1676731-0"}},
 {id="Skeleton", quest="tr_m7_ns_ic2", first=30, next=40, legacy="btwcp_skeleton", pay={["silver longsword"]=1,["t_imp_gold_helm_02"]=1},
  refs={"1847156-0"}},
 {id="Gears", quest="tr_m7_ho_divingforarns", first=10, next=30, legacy="btwcp_gears", pay={["misc_dwrv_gear00"]=10},
  refs={"1519468-0"}},
 {id="Enamor", quest="tg_ss_enamor", first=10, next=20, legacy="btwcp_enamor", pay={["glass_dagger_enamor"]=1,["bk_enamor"]=1},
  refs={"275002-0"}},
 {id="Bone", quest="eb_bone", first=20, last=30, next=40, legacy="btwcp_bone", pay={["misc_dwarfbone_unique"]=1},
  refs={"338697-0"}},
 {id="Nisirel", quest="tr_m2_tgi_complicatcomp", first=50, next=55, legacy="btwcp_nisirel", pay={["tr_m2_q_alchemicalformulas"]=1},
  refs={"1244484-0"}},
 {id="Mirara", quest="tr_m7_shisha_hh_2", first=20, next=nil, legacy="btwcp_mirara", pay={["tr_m7_shisha_hh_mirarafake"]=1}, stay=true, keep={tr_m7_shisha_hh_mirara=1}, prompt="Документы подменены. Передайте оригинал Налуру Хларару.",
  refs={"1850794-0"}},
 {id="Spoon", quest="tr_m3_eec_curse", first=10, next=20, pay={["tr_m4_q_silverspoon"]=1},
  refs={"1554342-0","2242343-0"}},
 {id="BoneReturn", quest="eb_bone", first=80, next=100, restore="misc_dwarfbone_unique",
  refs={"338697-0"}},
}
local placements={
 ["390613-0"]={"Balmora, Guild of Mages","de_p_desk_01_galbedir",-632.5576782226562,4.179666519165039,34.905181884765625},
 ["391423-0"]={"Vivec, Hlaalu Records","chest_small_02_hhrd",-604.0479736328125,43.45600128173828,-302.9580078125},
 ["215120-0"]={"Vivec, Guild of Mages","de_p_chest_02_sirilonwe",514.2559814453125,238.197998046875,-494.5119934082031},
 ["583249-0"]={"17, 15","tr_m1_fw_fedrinshipment",143832.78125,123526.6015625,320.6752624511719},
 ["849908-0"]={"Port Telvannis, Madar Senatam's House","tr_m1_q59_pr_basket_1",-124.30379486083984,61.52202224731445,35.25876235961914},
 ["849909-0"]={"Port Telvannis, Madar Senatam's House","tr_m1_q59_pr_basket_1",-178.1186981201172,42.34739685058594,35.25876235961914},
 ["849951-0"]={"Port Telvannis, Madar Senatam's House","tr_m1_q59_pr_basket_2",-134.69471740722656,1.7685939073562622,11.501514434814453},
 ["849865-0"]={"Port Telvannis, Madar Senatam's House","tr_m1_q59_pr_urn",-172.6896209716797,100.59099578857422,41.874393463134766},
 ["921203-0"]={"Nethre-Pulu, Miners' Shack","tr_m1_q_drinkschest",3671.04052734375,4317.1982421875,14610.1474609375},
 ["904302-0"]={"Ranyon-ruhn, Mine Office","tr_m1_q_desk_rathraq4",4521.93408203125,4329.17626953125,15604.6826171875},
 ["939405-0"]={"Baldrahn, Felres Narlis' Shack","tr_m2_q_6_felchest",4161.63427734375,3917.773681640625,15050.279296875},
 ["2037106-0"]={"Almas Thirr, Port Authority","tr_m3_hi_dreughcrate",4707.77001953125,3311.789306640625,12000.0},
 ["1993499-0"]={"Marog, Three Treasures Cornerclub","tr_m3_mahmist_bl",-285.0919494628906,1359.304931640625,-94.62918090820312},
 ["2150251-0"]={"Nanaav, Kinsmen Dormitories","tr_m3_nan_q_report_desk",-252.00001525878906,-186.00001525878906,413.17401123046875},
 ["1274165-0"]={"Bal Foyen, Atrius Manor: Residence","tr_m4_and_incthreat_dw",-389.7041015625,-1610.7889404296875,-330.32965087890625},
 ["1467196-0"]={"Bal Foyen, Fauler's Philters","tr_m4_ando_faulerchest",3679.275146484375,4549.80712890625,14998.4873046875},
 ["1449043-0"]={"0, -17","tr_m4_ando_nevusabarrel",5267.43310546875,-131949.59375,89.37100219726562},
 ["1429577-0"]={"Bodrum, Varalaryn Tradehouse","tr_m4_treram_chest",547.4092407226562,210.02120971679688,-614.6658935546875},
 ["1778729-0"]={"Narsis, Hlaalu Council Company Warehouse","tr_m7_eec_q3chest",-444.6531982421875,827.2061157226562,-30.291000366210938},
 ["1789699-0"]={"Narsis, Measurehall: Court Offices","tr_m7_hh_alvynu2_desk",4448.61181640625,4452.421875,12322.3388671875},
 ["1676731-0"]={"Ald Marak, Kogotel: Private Quarters","tr_m7_hh_hindsightchest",3754.34326171875,4277.5986328125,15094.61328125},
 ["1847156-0"]={"Sael-Hla","tr_m7_ns_ic2_skeleton",5402.51171875,9063.9853515625,12053.4892578125},
 ["1519468-0"]={"Hlan Oek, Shipbuilders and Sailors Hall: Basement","tr_m7_q_divingforarns_b",4688.966796875,4323.6943359375,14310.0},
 ["275002-0"]={"Ghostgate, Tower of Dusk Lower Level","de_p_chest_02salynsaret",-1405.76025390625,-48.10725021362305,-109.01666259765625},
 ["338697-0"]={"Vivec, Jeanne: Trader","com_chest_02_jeanne_u",779.1806030273438,150.3111114501953,-234.2071075439453},
 ["1244484-0"]={"Tel Gilan, Nisirel's Potions","tr_m2_q_nisirelchest",3940.87646484375,3968.61865234375,15477.1279296875},
 ["1850794-0"]={"Septim's Gate Pass, Main Keep","tr_m7_shisha_hh_q2desk",3827.957275390625,5122.85546875,14899.470703125},
 ["1554342-0"]={"Old Ebonheart, Vendicci Manor: Basement","tr_m3_q_eecchest",860.639892578125,4935.19091796875,12433.5302734375},
 ["2242343-0"]={"Old Ebonheart, Merxia Vendicci's Manor: Basement","tr_m3_q_eecchest",860.639892578125,4935.19091796875,12433.5302734375},
}

local routes,controlled={},{}
for _,rule in ipairs(deliveries)do
 for _,uid in ipairs(rule.refs)do
  routes[uid]=routes[uid]or{}
  routes[uid][#routes[uid]+1]=rule
 end
 if rule.legacy then controlled[rule.legacy]=true end
 if rule.compat then controlled[rule.compat]=true end
end
local function lower(s)return type(s)=='string'and s:lower()or''end
function M.isDeliveryGlobal(id)return controlled[lower(id)]==true end

local function journalReached(p,quest,stage)
 if not stage then return false end
 for _,item in ipairs(p.data.journal or{})do
  if item.type==enumerations.journal.ENTRY and lower(item.quest)==quest and item.index==stage then return true end
 end
 return false
end
local function legacyFlag(p,rule)
 if not rule.legacy then return nil end
 local vars=p.data.clientVariables and p.data.clientVariables.globals
 for id,item in pairs(vars or{})do
  if lower(id)==rule.legacy and type(item)=='table'then
   if item.intValue==1 or(rule.drinks and item.intValue==2)then return item.intValue end
  end
 end
end
local function receipts(p)
 local custom=p.data.customVariables
 local saved=custom and custom.btwQuestContainerDeliveries
 return type(saved)=='table'and saved or{}
end
local function deliveryValue(p,rule,saved)
 if saved[rule.id]then return saved[rule.id]end
 if rule.stay or journalReached(p,rule.quest,rule.next)then
  return legacyFlag(p,rule)or(rule.next and 1)
 end
end
function M.sendDeliveryGlobals(pid,p)
 local saved=receipts(p);local short=enumerations.variableType.SHORT
 tes3mp.ClearClientGlobals()
 for _,rule in ipairs(deliveries)do
  local done=deliveryValue(p,rule,saved)
  -- -1 disables the old proximity debit. The bone's ghost checks >0, but
  -- the old proximity return requires ==1, so use 2 until the chest is clicked.
  if rule.id=='Bone'then
   if saved.BoneReturn or journalReached(p,rule.quest,100)then done=0
   elseif done then done=2 end
  end
  if rule.legacy then tes3mp.AddClientGlobalInteger(rule.legacy,done or -1,short)end
  if rule.compat then tes3mp.AddClientGlobalInteger(rule.compat,done and 1 or 0,short)end
 end
 tes3mp.SendClientScriptGlobal(pid,false,false)
end

local function owned(inv)
 local counts={}
 for _,item in pairs(inv or{})do
  if type(item)=='table'then
   local id=lower(item.refId);local n=item.count
   if id~=''and type(n)=='number'and n>0 and n<=2147483647 and n==math.floor(n)then
    counts[id]=math.min(2147483647,(counts[id]or 0)+n)
   end
  end
 end
 return counts
end
local function hasAll(counts,required)
 for id,n in pairs(required or{})do if (counts[id]or 0)<n then return false end end
 return true
end
local function plan(p,rule,object)
 local inv=p.data.inventory;local count=owned(inv)
 if not hasAll(count,rule.keep)then return nil end
 if rule.stock and object and object.inventory and not hasAll(owned(object.inventory),rule.stock)then return nil end
 local amount,value={},1
 if rule.drinks then
  local wine='t_imp_drink_winewolfsbl_01';local brew='potion_local_brew_01'
  local good=math.min(5,count[wine]or 0)
  if good+(count[brew]or 0)<5 then return nil end
  if good>0 then amount[wine]=good end
  if good<5 then amount[brew]=5-good else value=2 end
 else for id,n in pairs(rule.pay or{})do amount[id]=n end end
 if not hasAll(count,amount)then return nil end
 local updated,changed={},{}
 for _,item in pairs(inv or{})do
  if type(item)~='table'then return nil end
  local id=lower(item.refId);local remaining=amount[id]
  if remaining and remaining>0 and type(item.count)=='number'and item.count>0 and item.count<=2147483647 and item.count==math.floor(item.count)then
   local debit=math.min(item.count,remaining)
   remaining=remaining-debit;amount[id]=remaining;changed[id]=true
   if debit<item.count then
    local copyItem=copy(item);copyItem.count=item.count-debit;updated[#updated+1]=copyItem
   end
  else updated[#updated+1]=item end
 end
 if rule.restore and (count[rule.restore]or 0)==0 then
  updated[#updated+1]={refId=rule.restore,count=1,charge=-1,enchantmentCharge=-1,soul=''}
  changed[rule.restore]=true
 end
 return updated,changed,value
end
local function closeEnough(pid,pos)
 local x,y,z=tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid)
 local function finite(v)return type(v)=='number'and v==v and math.abs(v)<math.huge end
 if not(finite(x)and finite(y)and finite(z)and finite(pos[1])and finite(pos[2])and finite(pos[3]))then return false end
 return (x-pos[1])^2+(y-pos[2])^2+(z-pos[3])^2<=384^2
end
local function decline()return customEventHooks.makeEventStatus(false,false)end

function M.activateDelivery(status,pid,cell,objects,players)
 if status.validDefaultHandler==false or not BTWQuest.mergedMaster
  or tes3mp.GetObjectListOrigin()~=enumerations.packetOrigin.CLIENT_GAMEPLAY
  or next(players or{})then return end
 local uid,input=next(objects or{})
 if not uid or next(objects,uid)or input.activatingPid~=pid then return end
 local place=placements[uid]
 if not place or lower(input.refId)~=place[2]or lower(cell)~=lower(place[1])
  or lower(tes3mp.GetCell(pid))~=lower(cell)then return end
 local p=Players and Players[pid]
 if not p or not p:IsLoggedIn()then return end
 local loaded=LoadedCells and LoadedCells[cell]
 local object=loaded and loaded.data.objectData[uid]
 if object and (object.state==false or lower(object.refId)~=place[2])then return end
 for _,deleted in pairs(loaded and loaded.data.packets and loaded.data.packets.delete or{})do
  if deleted==uid then return end
 end
 local pos={place[3],place[4],place[5]}
 if object and object.location then
  local current=object.location;pos={current.posX,current.posY,current.posZ}
 end
 if not closeEnough(pid,pos)then return end
 if not BTWQuest.retryDelivery(pid,p)then return decline()end

 local stages=BTWQuest.targets100.stages(p);local saved=receipts(p)
 for _,rule in ipairs(routes[uid])do
  local stage=stages[rule.quest]or 0
  local limit=rule.last or rule.next or rule.first+1
  if stage>=rule.first and stage<limit then
   if rule.restore and not journalReached(p,rule.quest,40)then return end
   for q,max in pairs(rule.guards or{})do if (stages[q]or 0)>=max then return end end
   if deliveryValue(p,rule,saved)then return end
   local inventory,changed,value=plan(p,rule,object)
   if not inventory then return end -- Allow vanilla opening to take an original needed for a swap.
   if BTWQuest.commitDelivery(pid,rule,inventory,changed,value)then
    tes3mp.SendMessage(pid,(rule.prompt or 'Предметы переданы. Запись добавлена в журнал.')..'\n',false)
   else
    tes3mp.SendMessage(pid,'Не удалось зачесть передачу предметов. Повторите активацию.\n',false)
   end
   return decline()
  end
 end
end
return M
