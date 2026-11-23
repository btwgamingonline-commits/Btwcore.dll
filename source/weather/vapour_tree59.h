#ifndef BTW_VAPOUR_TREE59_H
#define BTW_VAPOUR_TREE59_H
/* OSG 3.6: Geode is a Group; Geometry/Drawable is a Node, NOT a Group.
 * Use the dynamic virtual cast at every node. Never invoke Group::asGroup
 * directly on a Drawable. The latter can reinterpret arbitrary member bytes
 * as a vector and bind/cull memory which is not an osg::Node. */
typedef struct {
 void *(*group)(void *);
 unsigned (*children)(const void *);
 void *(*child)(void *,unsigned);
 int (*bind)(void *,void *);
} VapourTree59;
static int vapour_tree59(const VapourTree59 *api,void *node,void *uniform,unsigned depth,unsigned *visited){
 if(!node||depth>24u||++*visited>512u||!api->bind(node,uniform))return 0;
 void *group=api->group(node);if(!group)return 1;
 unsigned count=api->children(group);if(count>256u)return 0;
 for(unsigned i=0;i<count;++i)if(!vapour_tree59(api,api->child(group,i),uniform,depth+1u,visited))return 0;
 return 1;
}
#endif
