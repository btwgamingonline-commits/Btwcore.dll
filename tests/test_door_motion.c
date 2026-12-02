#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../source/doorpreview/door_motion.h"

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
    double shiftedEye[3],shiftedCenter[3];
    door_camera_pose(shiftedEye,shiftedCenter,eye,center,up,0.f);
    assert(shiftedEye[2]==eye[2]&&shiftedCenter[2]==center[2]);
    door_camera_pose(shiftedEye,shiftedCenter,eye,center,up,.5f);
    assert(fabs(shiftedEye[2]-47.2)<1e-10);
    assert(fabs(shiftedCenter[2]-shiftedEye[2]+.025)<1e-10);
    assert(shiftedCenter[1]-shiftedEye[1]==center[1]-eye[1]);
    door_camera_pose(shiftedEye,shiftedCenter,eye,center,up,1.f);
    assert(fabs(shiftedEye[2]-eye[2])<1e-10&&fabs(shiftedCenter[2]-center[2])<1e-10);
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
    puts("PASS door easing at 5–240 FPS, blocked-angle phase, hinge invariance, hatch and camera motion");
    return 0;
}
