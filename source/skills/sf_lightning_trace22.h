#ifndef BTW_SF_LIGHTNING_TRACE22_H
#define BTW_SF_LIGHTNING_TRACE22_H
/* The production path calls this kernel once per electrical segment. Native
   collision and native damage remain the engine's responsibility. */
typedef struct {
 void (*sweep)(void *,const float *);
 void (*position)(void *,float *);
 int (*active)(void *);
 void (*cleanup)(void *);
 void (*beam)(void *,const float *,const float *);
} Sf22TraceOps;
static int sf22_trace(const Sf22TraceOps *ops,void *context,const float start[3],const float end[3],float actual[3]){
 if(!ops||!ops->sweep||!ops->position||!ops->active||!ops->cleanup||!start||!end||!actual)return -1;
 ops->sweep(context,end);ops->position(context,actual);
 if(ops->beam)ops->beam(context,start,actual);
 int hit=!ops->active(context);
 if(!hit)ops->cleanup(context); /* No phantom range-end explosion. */
 return hit;
}
#endif
