#version 120
/* Genuine 3D density and bounded Beer-Lambert ray integration.
 * Reference: diharaw/volumetric-clouds, pinned provenance and MIT license in
 * vendor/diharaw/. Legacy GL120 integration and procedural density are local. */
#ifndef BTW_STEPS
#define BTW_STEPS 12
#endif
#ifndef BTW_LIGHT_STEPS
#define BTW_LIGHT_STEPS 1
#endif
#ifndef BTW_RELIEF
#define BTW_RELIEF 0.60
#endif
#ifndef BTW_DEPTH
#define BTW_DEPTH 0.45
#endif
uniform vec4 btwCloudWeather; // coverage,density,base,thickness
uniform vec4 btwCloudShape; // extinction,detail,dust,precipitation
uniform vec4 btwCloudWind; // accumulated world advection XY, current direction XY
uniform vec4 btwCloudEye;
uniform vec4 btwCloudSun;
uniform vec4 btwCloudSunColour;
uniform vec4 btwCloudAmbient;
uniform vec4 btwCloudFog;
varying vec3 btwWorldRay;
varying float btwHorizon;
float hash31(vec3 p){
    p=fract(p*0.1031);p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
float noise3(vec3 p){
    vec3 i=floor(p),f=fract(p);f=f*f*(3.0-2.0*f);
    return mix(mix(mix(hash31(i),hash31(i+vec3(1,0,0)),f.x),
                   mix(hash31(i+vec3(0,1,0)),hash31(i+vec3(1,1,0)),f.x),f.y),
               mix(mix(hash31(i+vec3(0,0,1)),hash31(i+vec3(1,0,1)),f.x),
                   mix(hash31(i+vec3(0,1,1)),hash31(i+vec3(1,1,1)),f.x),f.y),f.z);
}
float density(vec3 p,bool detail){
    float h=(p.z-btwCloudWeather.z)/btwCloudWeather.w;
    if(h<=0.0||h>=1.0)return 0.0;
    vec3 q=vec3((p.xy-btwCloudWind.xy)*0.00016,h*2.2);
    float n=noise3(q);
    if(detail)n=n*0.73+noise3(q*2.07+vec3(17.1,4.3,9.8))*0.27;
    float threshold=mix(0.76,0.20,clamp(btwCloudWeather.x,0.0,1.0));
    float body=smoothstep(threshold,threshold+0.19,n);
    float envelope=smoothstep(0.0,0.16,h)*(1.0-smoothstep(0.58,1.0,h));
    return body*envelope*btwCloudWeather.y;
}
float sunlight(vec3 p,vec3 sun){
    float distance=btwCloudWeather.w*0.65;
    float optical=0.0;
    for(int j=0;j<BTW_LIGHT_STEPS;++j){
        float s=(float(j)+0.65)/float(BTW_LIGHT_STEPS);
        optical+=density(p+sun*(distance*s),false)*distance/float(BTW_LIGHT_STEPS);
    }
    return exp(-optical*(0.00042+BTW_DEPTH*0.00022)*btwCloudShape.x);
}
void main(){
    vec3 ray=normalize(btwWorldRay),eye=btwCloudEye.xyz;
    float low=btwCloudWeather.z,high=low+btwCloudWeather.w;
    float nearT=0.0,farT=120000.0;
    if(abs(ray.z)<0.00001){if(eye.z<low||eye.z>high){gl_FragColor=vec4(0);return;}}
    else{
        float a=(low-eye.z)/ray.z,b=(high-eye.z)/ray.z;
        nearT=max(0.0,min(a,b));farT=min(120000.0,max(a,b));
    }
    if(farT<=nearT||btwHorizon<=0.0||btwCloudWeather.x<=0.0){gl_FragColor=vec4(0);return;}
    vec3 sun=normalize(btwCloudSun.xyz);
    float stepT=(farT-nearT)/float(BTW_STEPS);
    float trans=1.0;vec3 colour=vec3(0.0);
    float mu=dot(ray,sun),g=0.35;
    float phase=(1.0-g*g)/pow(max(0.1,1.0+g*g-2.0*g*mu),1.5);
    vec3 ambient=max(btwCloudAmbient.rgb,vec3(0.006));
    vec3 solar=btwCloudSunColour.rgb;
    float dust=clamp(btwCloudShape.z,0.0,1.0);
    vec3 tint=mix(vec3(1.0),vec3(0.67,0.52,0.39),dust);
    for(int i=0;i<BTW_STEPS;++i){
        vec3 p=eye+ray*(nearT+(float(i)+0.5)*stepT);
        float d=density(p,true);
        if(d>0.0001){
            float light=sunlight(p,sun);
            float opacity=1.0-exp(-d*stepT*btwCloudShape.x*(0.00045+BTW_DEPTH*0.00020));
            vec3 lit=ambient*(0.65+0.35*light)+solar*(0.18+light*(0.52+BTW_RELIEF*0.40))*min(phase,2.2);
            colour+=trans*opacity*lit*tint;trans*=1.0-opacity;
            if(trans<0.015)break;
        }
    }
    float alpha=(1.0-trans)*clamp(btwHorizon,0.0,1.0);
    vec3 rgb=colour/max(1.0-trans,0.0001);
    float haze=clamp(nearT/120000.0,0.0,1.0)*btwCloudAmbient.a;
    rgb=mix(rgb,btwCloudFog.rgb,haze);
    gl_FragColor=vec4(rgb,alpha);
}
