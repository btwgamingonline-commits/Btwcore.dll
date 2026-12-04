#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../source/doorpreview/door_motion.h"
#include "../source/doorpreview/door_presentation227.h"

static void check_frame_rate(unsigned fps)
{
    float progress=0.f;
    for(unsigned frame=1;frame<=fps+1;++frame) {
        float step=door_step_time(progress,1.f/fps);
        assert(step>=0.f&&step<=2.f/fps+0.00002f);
        progress=door_unit(progress+step);
        float expected=door_ease((float)frame/fps);
        assert(fabsf(progress-expected)<0.0005f);
    }
    assert(progress==1.f);
}

static void check_hinge(unsigned axis,const double hinge[3])
{
    const double base[4]={0.,0.,sin(.3),cos(.3)};
    const float position[3]={180.f,-260.f,42.f};
    double rotated[4],before[3],after[3];
    float shifted[3];
    door_preview_pose(rotated,shifted,base,position,hinge,axis,.1745329252);
    door_quat_vector(before,base,hinge);
    door_quat_vector(after,rotated,hinge);
    for(unsigned k=0;k<3;++k)
        assert(fabs((position[k]+before[k])-(shifted[k]+after[k]))<.0001);
    const double qlen=rotated[0]*rotated[0]+rotated[1]*rotated[1]+rotated[2]*rotated[2]+rotated[3]*rotated[3];
    assert(fabs(qlen-1.)<1e-10);
    door_preview_pose(rotated,shifted,base,position,hinge,axis,0.);
    for(unsigned k=0;k<3;++k)
        assert(shifted[k]==position[k]);
}
static void check_camera(void)
{
    const double eye[3]={4.,8.,50.}, center[3]={4.,9.,50.}, up[3]={0.,0.,1.};
    const double approach[3]={12.,0.,0.};
    double shiftedEye[3],shiftedCenter[3];
    door_camera_pose(shiftedEye,shiftedCenter,eye,center,up,approach,0.f);
    for(unsigned k=0;k<3;++k)
        assert(shiftedEye[k]==eye[k]&&shiftedCenter[k]==center[k]);
    door_camera_pose(shiftedEye,shiftedCenter,eye,center,up,approach,.5f);
    assert(shiftedEye[0]==eye[0]+12.&&shiftedCenter[0]==center[0]+12.);
    assert(fabs(shiftedEye[2]-46.4)<1e-10);
    assert(fabs(shiftedCenter[2]-shiftedEye[2]+sin(.045))<1e-10);
    assert(fabs(shiftedCenter[1]-shiftedEye[1]-cos(.045))<1e-10);
    door_camera_pose(shiftedEye,shiftedCenter,eye,center,up,approach,1.f);
    for(unsigned k=0;k<3;++k)
        assert(fabs(shiftedEye[k]-eye[k])<1e-10&&fabs(shiftedCenter[k]-center[k])<1e-10);
}
static void check_presentation(void)
{
    DoorTimeline227 timeline={0};
    DoorCameraMailbox227 mail={0};
    DoorCameraFrame227 frame={0};
    double approach[3]={12.,0.,0.};
    assert(!door_camera_read227(&mail,&frame));
    float p=door_timeline_advance227(&timeline,.8f);
    assert(p>.32f&&p<.34f&&!timeline.finalSubmitted);
    door_camera_publish227(&mail,11,1,p,approach);
    assert(door_camera_read227(&mail,&frame)&&frame.generation==11&&frame.approach[0]==12.);
    door_camera_observed227(&mail,frame.generation);
    assert(door_camera_was_observed227(&mail,11));
    assert(door_timeline_advance227(&timeline,.8f)>.65f&&!timeline.finalSubmitted);
    assert(door_timeline_advance227(&timeline,.8f)==1.f&&timeline.finalSubmitted);
    door_camera_publish227(&mail,11,0,0,0);
    assert(!door_camera_read227(&mail,&frame));
    door_camera_publish227(&mail,12,1,.5f,approach);
    door_camera_observed227(&mail,11);
    assert(!door_camera_was_observed227(&mail,12));
    assert(door_camera_read227(&mail,&frame)&&frame.generation==12);
}
int main(void)
{
    check_frame_rate(5);
    check_frame_rate(20);
    check_frame_rate(60);
    check_frame_rate(144);
    check_frame_rate(240);
    assert(door_step_time(0.,1.f/60)<door_step_time(.45,1.f/60));
    assert(door_step_time(.95,1.f/60)<door_step_time(.45,1.f/60));
    float blocked=.3f,step=door_step_time(blocked,1.f/60);
    for(unsigned i=0;i<10;++i)
        assert(door_step_time(blocked,1.f/60)==step);
    check_hinge(2,(const double[]){-68.,0.,0.});
    check_hinge(0,(const double[]){0.,-62.,0.});
    check_camera();
    check_presentation();
    puts("PASS door easing at 5–240 FPS, blocked-angle phase, hinge invariance, hatch and camera motion");
    return 0;
}
