varying vec3 btwArrowLocal91;
uniform vec4 btwArrowMin91;
uniform vec4 btwArrowMax91;
uniform vec4 btwArrowClock91;
vec3 btwArrowRadiance91(){
    vec3 p=btwArrowLocal91;
    float t=btwArrowClock91.x;
    float axis=btwArrowMax91.w;
    float along=axis<0.5?p.x:(axis<1.5?p.y:p.z);
    vec2 crossSection=axis<0.5?p.yz:(axis<1.5?p.xz:p.xy);
    float curl=sin(dot(p,vec3(13.0,9.0,17.0))-t*7.0)
              +0.5*sin(dot(p,vec3(-21.0,19.0,11.0))+t*11.0);
    float wave=0.5+0.5*sin(6.2831853*(along*2.0-t*3.0)+curl);
    float filament=pow(wave,7.0);
    float pulse=0.5+0.5*sin(6.2831853*(along-t*2.0));
    float kind=btwArrowMin91.w;
    if(kind<1.5){
        return vec3(1.0,0.15,0.015)*(0.32+0.5*wave)
             +vec3(1.0,0.76,0.16)*filament*1.65;
    }
    if(kind<2.5){
        float veins=pow(0.5+0.5*sin(dot(crossSection,vec2(19.0,-15.0))
                     +along*15.0-t*8.0+curl),5.0);
        return vec3(0.12,0.8,0.025)*(0.30+0.25*pulse)
             +vec3(0.48,1.0,0.09)*veins*1.25;
    }
    if(kind<3.5){
        float arc=pow(0.5+0.5*cos(along*30.0+curl*3.5-t*18.0),16.0);
        float flash=0.55+0.45*pow(0.5+0.5*sin(t*31.0),3.0);
        return vec3(0.08,0.3,0.9)*0.35
             +vec3(0.55,0.85,1.0)*arc*(1.2+flash);
    }
    vec3 hue=0.55+0.45*cos(vec3(0.0,2.1,4.2)+along*9.0-t*5.0+curl);
    return vec3(0.27,0.15,0.6)*0.4+hue*(0.35+1.65*filament);
}
