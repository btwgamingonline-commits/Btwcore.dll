#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../source/brutalcombat/BTWBrutal44.h"

static void test_direction(void)
{
    assert(btw_brutal_direction44(1.f,0.f)==1);
    assert(btw_brutal_direction44(-1.f,0.f)==1);
    assert(btw_brutal_direction44(.1f,.9f)==2);
    assert(btw_brutal_direction44(0.f,-1.f)==2);
    assert(btw_brutal_direction44(1.f,1.f)<0);
    assert(btw_brutal_direction44(.2f,.1f)<0);
    assert(btw_brutal_direction44(NAN,-1.f)<0);
}

static void test_adrenaline(void)
{
    BtwAdrenaline44 meter={0};
    btw_adrenaline_hit44(&meter,10,0.f,200.f,80.f,100.f,1.f);
    assert(!meter.exchanged&&!meter.points);
    btw_adrenaline_hit44(&meter,50,20.f,200.f,80.f,100.f,.9f);
    assert(meter.exchanged&&meter.points>0.f&&meter.points<15.f);
    const float partial=meter.points;
    btw_adrenaline_damage44(&meter,100,10.f,100.f);
    assert(meter.points<partial&&meter.exchangeAt==100);
    for(unsigned i=0;i<5;i++)btw_adrenaline_hit44(&meter,200+i*100,200.f,500.f,80.f,100.f,.9f);
    assert(meter.points==100.f);
    btw_adrenaline_step44(&meter,3500,1,0);
    btw_adrenaline_damage44(&meter,3600,80.f,100.f);
    assert(meter.points==100.f);
    btw_adrenaline_step44(&meter,8700,0,0);
    assert(meter.points<100.f);
    assert(btw_adrenaline_damage_bonus44(40.f,60.f,100.f)==60.f);
    assert(btw_adrenaline_damage_bonus44(60.f,25.f,100.f)==60.f);
    assert(btw_adrenaline_damage_bonus44(0.f,60.f,100.f)==0.f);
    assert(btw_adrenaline_damage_bonus44(90.f,100.f,100.f)==110.f);
}

static void test_slide(void)
{
    BtwSlide44 slide={0};
    for(unsigned i=0;i<6;i++)
        assert(!btw_slide_step44(&slide,.10f,1,1,0,0.f,300.f,100.f,100.f).speed);
    assert(!btw_slide_step44(&slide,.10f,1,0,1,0.f,300.f,100.f,100.f).speed);
    for(unsigned i=0;i<4;i++)
        assert(!btw_slide_step44(&slide,.10f,1,1,0,345.f,300.f,100.f,100.f).speed);
    BtwSlideStep44 entry=btw_slide_step44(&slide,.10f,1,0,1,345.f,300.f,100.f,100.f);
    assert(entry.speed==345.f&&entry.cost>44.f&&entry.cost<45.f);
    BtwSlideStep44 glide=btw_slide_step44(&slide,.10f,1,0,1,310.f,300.f,100.f-entry.cost,100.f);
    assert(!glide.cost&&glide.speed<entry.speed&&glide.speed>0.f);
    assert(!btw_slide_step44(&slide,.10f,1,0,1,0.f,300.f,100.f-entry.cost,100.f).speed);
    assert(!slide.active);
    assert(!btw_slide_step44(&slide,.10f,1,1,1,350.f,300.f,100.f,100.f).speed);
    for(unsigned i=0;i<4;i++)btw_slide_step44(&slide,.10f,1,1,0,350.f,300.f,50.f,100.f);
    assert(!btw_slide_step44(&slide,.10f,1,0,1,350.f,300.f,50.f,100.f).speed);
    assert(!btw_slide_step44(&slide,.10f,0,0,1,350.f,300.f,100.f,100.f).speed);
}

static void test_throw(void)
{
    const double flat[4]={0.,0.,0.,1.},vertical[4]={.70710678118655,0.,0.,.70710678118655};
    double light[4],heavy[4],fast[4];
    assert(btw_throw_orientation44(flat,800.f,.25f,light));
    assert(btw_throw_orientation44(flat,800.f,.95f,heavy));
    assert(btw_throw_orientation44(flat,1600.f,.95f,fast));
    const double z=2.*heavy[0]*heavy[3];
    assert(z>0.&&z<.105&&heavy[0]>light[0]&&fast[0]<heavy[0]);
    assert(fabs(heavy[0]*heavy[0]+heavy[3]*heavy[3]-1.)<1.e-10);
    assert(!btw_throw_orientation44(vertical,800.f,1.f,heavy));
    assert(!btw_throw_orientation44(flat,0.f,1.f,heavy));
}

static void test_jump(void)
{
    BtwJumpStart44 jump={0};
    assert(!btw_jump_started44(&jump,1,1,10.f,.016f));
    assert(!btw_jump_started44(&jump,0,0,10.f,.016f));
    assert(btw_jump_started44(&jump,0,0,13.f,.016f));
    assert(!btw_jump_started44(&jump,0,1,17.f,.016f));
    assert(!btw_jump_started44(&jump,1,0,10.f,.016f));
    assert(!btw_jump_started44(&jump,0,0,15.f,.016f));
    assert(!btw_jump_started44(&jump,1,1,10.f,.016f));
    assert(!btw_jump_started44(&jump,0,0,150.f,.016f));
    assert(!btw_jump_started44(&jump,1,1,10.f,.016f));
    assert(!btw_jump_started44(&jump,-1,1,14.f,.016f));
    assert(!btw_jump_started44(&jump,0,0,16.f,.016f));
    assert(btw_jump_fatigue_cost44(1.f,100.f,50.f,0.f)==1.f);
    assert(btw_jump_fatigue_cost44(0.f,100.f,50.f,0.f)==0.f);
    assert(btw_jump_fatigue_cost44(100.f,100.f,100.f,0.f)<
           btw_jump_fatigue_cost44(100.f,100.f,0.f,1.f));
    assert(btw_jump_fatigue_cost44(100.f,100.f,NAN,1.f)==0.f);
}

int main(void)
{
    test_direction();test_adrenaline();test_slide();test_throw();test_jump();
    puts("PASS Brutal 0.4.4 direction, adrenaline, slide, throw and one-shot jump fatigue");
    return 0;
}
