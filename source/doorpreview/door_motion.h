#ifndef BTW_DOOR_MOTION_H
#define BTW_DOOR_MOTION_H

static float door_unit(float x)
{
    return x < 0.f ? 0.f : x > 1.f ? 1.f : x;
}

static float door_ease(float t)
{
    t = door_unit(t);
    return t < .5f ? 2.f*t*t : 1.f-2.f*(1.f-t)*(1.f-t);
}

/* Invert the easing from the actual native angle. A frame rejected by the
 * collision solver keeps its old angle, so it also keeps its phase. */
static float door_step_time(float progress, float duration)
{
    const float p = door_unit(progress);
    const float phase = p < .5f ? (float)sqrt(.5f*p)
        : 1.f-(float)sqrt(.5f*(1.f-p));
    const float next = phase + duration;
    if (next >= 1.f)
        return 1.f-p+0.00001f;  /* Let native clamping hit the exact end stop. */
    return door_ease(next)-p;
}

/* Hamilton product. PAT uses quaternion components in x,y,z,w order. */
static void door_quat_mul(double out[4], const double a[4], const double b[4])
{
    out[0]=a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1];
    out[1]=a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0];
    out[2]=a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3];
    out[3]=a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2];
}

static void door_quat_vector(double out[3], const double q[4], const double v[3])
{
    const double vector[4]={v[0],v[1],v[2],0.};
    const double inverse[4]={-q[0],-q[1],-q[2],q[3]};
    double intermediate[4], result[4];
    door_quat_mul(intermediate,q,vector);
    door_quat_mul(result,intermediate,inverse);
    for(unsigned i=0;i<3;++i)out[i]=result[i];
}

static void door_preview_pose(double orient[4], float origin[3], const double base[4],
                              const float position[3], const double hinge[3],
                              unsigned axis, double angle)
{
    double turn[4]={0.,0.,0.,cos(angle*.5)};
    turn[axis]=sin(angle*.5);
    door_quat_mul(orient,base,turn);
    double before[3], after[3];
    door_quat_vector(before,base,hinge);
    door_quat_vector(after,orient,hinge);
    for(unsigned i=0;i<3;++i)origin[i]=position[i]+(float)(before[i]-after[i]);
}

/* Rendering only. Begin and end on the engine camera, retaining the frame's
 * head bob, shoulder view, yaw, and input. */
static void door_camera_pose(double eyeOut[3],double centerOut[3],const double eye[3],
                             const double center[3],const double up[3],
                             const double approach[3],float progress)
{
    if(!(progress>0.f&&progress<1.f)){
        for(unsigned i=0;i<3;++i){eyeOut[i]=eye[i];centerOut[i]=center[i];}
        return;
    }
    const double phase=sin(3.14159265358979323846*progress);
    const double weight=phase*phase;
    double direction[3],vertical[3],length2=0.,up2=0.;
    for(unsigned i=0;i<3;++i){
        direction[i]=center[i]-eye[i];length2+=direction[i]*direction[i];
        up2+=up[i]*up[i];
    }
    if(!(length2>1.e-10&&length2<1.e12&&up2>1.e-10&&up2<1.e12)){
        for(unsigned i=0;i<3;++i){eyeOut[i]=eye[i];centerOut[i]=center[i];}
        return;
    }
    const double length=sqrt(length2),upLength=sqrt(up2);
    double dot=0.,ortho2=0.;
    for(unsigned i=0;i<3;++i){vertical[i]=up[i]/upLength;dot+=vertical[i]*direction[i]/length;}
    double orthogonal[3];
    for(unsigned i=0;i<3;++i){
        orthogonal[i]=vertical[i]-dot*direction[i]/length;
        ortho2+=orthogonal[i]*orthogonal[i];
    }
    /* Rotate the look direction by a genuine small pitch, independent of
       eye/target separation. Preserve the engine's roll and view basis. */
    const double tilt=.045*weight;
    const double pitchScale=ortho2>1.e-8?length*sin(tilt)/sqrt(ortho2):0.;
    const double viewScale=ortho2>1.e-8?cos(tilt):1.;
    for(unsigned i=0;i<3;++i){
        const double shift=(approach[i]-vertical[i]*3.6)*weight;
        eyeOut[i]=eye[i]+shift;
        centerOut[i]=eyeOut[i]+direction[i]*viewScale-orthogonal[i]*pitchScale;
    }
}

#endif
