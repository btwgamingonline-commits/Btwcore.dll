/* Inventory-owned launchers. No persistent widget pointers: MyGUI can recreate
 * the inventory on logout/UI reload. Existing module input hooks own actions. */
static const char *inventoryModuleNames190[3]={
 "BTWAuctionInventory190","BTWCraftInventory190","BTWInventorySupport190"
};
static const char *inventoryModuleLabels190[3]={"Аукцион","Крафт","Поддержать"};
static void inventory_module_rect190(void *widget,Rect next){
 const Rect *current=get_coord((char*)widget+8);
 if(current&&(current->x!=next.x||current->y!=next.y||current->w!=next.w||current->h!=next.h))
  rect_set(widget,next);
}
static void inventory_modules190(void *wm,int shown){
 void *root=window(wm,GUI_INVENTORY);
 if(!skillsWidgetName162||!skillsFindChild163||!inventory_skills_live163(root))return;
 const NativeString *name=skillsWidgetName162(root);
 if(!readable(name,sizeof(*name))||name->size<5||name->size>240||name->capacity<name->size)return;
 const char *full=name->capacity<16?name->data.small:name->data.heap;
 size_t prefix=name->size-5;
 if(!readable(full,(size_t)name->size)||memcmp(full+prefix,"_Main",5))return;
 void *right=inventory_skills_named174(root,full,prefix,"RightPane");
 void *categories=inventory_skills_named174(root,full,prefix,"Categories");
 void *items=inventory_skills_named174(root,full,prefix,"ItemView");
 if(!inventory_skills_live163(right)||!inventory_skills_live163(categories)||!inventory_skills_live163(items))return;
 shown=shown&&visible(root);
 void *buttons[3]={0};
 for(int i=0;i<3;i++){
  NativeString key=borrowed(inventoryModuleNames190[i]);
  buttons[i]=skillsFindChild163(root,&key);
  if(!inventory_skills_live163(buttons[i]))buttons[i]=0;
  if(!buttons[i]&&shown){
   buttons[i]=make(right,"Button","MW_Button",inventoryModuleNames190[i],0,0,1,26);
   if(inventory_skills_live163(buttons[i])){
    /* Bypass the long-lived caption cache for newly allocated widgets. */
    unsigned char text[256] __attribute__((aligned(16)))={0};
    ustring_ctor(text,inventoryModuleLabels190[i]);text_caption(buttons[i],text);ustring_dtor(text);
   }else buttons[i]=0;
  }
  if(buttons[i]&&visible(buttons[i])!=shown)widget_visible(buttons[i],shown);
 }
 if(!shown)return;
 const Rect *rr=get_coord((char*)right+8),*cr=get_coord((char*)categories+8),*ir=get_coord((char*)items+8);
 if(!rr||!cr||!ir||rr->w<=0)return;
 Rect cat=*cr,item=*ir;
 int bottom=item.y+item.h,width=rr->w;
 const int sizes[3]={100,90,130},gap=4,height=26,total=328;
 int inlineRow=width>=350+gap+total;
 cat.w=inlineRow?width-gap-total:width;
 inventory_module_rect190(categories,cat);
 int x=inlineRow?cat.w+gap:0,y=inlineRow?cat.y:cat.y+cat.h+gap;
 int end=y+height;
 for(int i=0;i<3;i++){
  int w=mini(sizes[i],width);
  if(x&&x+w>width){x=0;y+=height+gap;}
  if(buttons[i])inventory_module_rect190(buttons[i],(Rect){x,y,w,height});
  x+=w+gap;end=y+height;
 }
 item.y=end+gap;
 if(item.y<cat.y+cat.h+gap)item.y=cat.y+cat.h+gap;
 /* A very short inventory can show no items; never create negative geometry. */
 if(item.y>bottom)item.y=bottom;
 item.h=bottom-item.y;
 inventory_module_rect190(items,item);
}
