#ifndef BTW_ARROW_SHADER_PATCH91_H
#define BTW_ARROW_SHADER_PATCH91_H
#include "arrow_shader91.h"
#define ARROW_FOG91 "gl_FragData[0].xyz = mix(gl_FragData[0].xyz, gl_Fog.color.xyz, fogValue);"
/* Preserve native transforms, alpha/lighting and fog, scoped to own shaders. */
static int arrow_shader_patch91(char*out,size_t cap,const char*src,size_t n,int vertex){
 const char*main=0,*brace=0;unsigned count=0;
 if(!out||!src||n>524288u||src[n])return 0;
 for(size_t i=0;i+9<n;i++)if(!memcmp(src+i,"void main",9)){main=src+i;count++;}
 if(count!=1)return 0;for(brace=main;*brace&&*brace!='{';brace++){}if(!*brace)return 0;
 const char*decl=vertex?"varying vec3 btwArrowLocal91;uniform vec4 btwArrowMin91;uniform vec4 btwArrowMax91;\n":arrow_fragment_body91;
 const char*insert=vertex?"\nbtwArrowLocal91=(gl_Vertex.xyz-btwArrowMin91.xyz)/max(btwArrowMax91.xyz-btwArrowMin91.xyz,vec3(0.00001));\n":"gl_FragData[0].xyz += btwArrowRadiance91();\n";
 const char*at=vertex?brace+1:0;
 if(!vertex){count=0;size_t m=sizeof(ARROW_FOG91)-1;for(size_t i=0;i+m<=n;i++)if(!memcmp(src+i,ARROW_FOG91,m)){at=src+i;count++;}if(count!=1)return 0;}
 size_t before=(size_t)(main-src),middle=(size_t)(at-main),tail=n-(size_t)(at-src),d=strlen(decl),a=strlen(insert);
 if(n+d+a>=cap)return 0;
 memcpy(out,src,before);memcpy(out+before,decl,d);memcpy(out+before+d,main,middle);
 memcpy(out+before+d+middle,insert,a);memcpy(out+before+d+middle+a,at,tail);out[n+d+a]=0;return 1;
}
static int arrow_bounds91(const float*b,float*lo,float*hi,unsigned kind){
 if(!b||kind<1||kind>4)return 0;float largest=0;unsigned axis=0;
 for(unsigned i=0;i<3;i++){if(!(b[i]>=-1e7f&&b[i]<=1e7f&&b[i+3]>=b[i]&&b[i+3]<=1e7f))return 0;lo[i]=b[i];hi[i]=b[i+3];float e=hi[i]-lo[i];if(e>largest){largest=e;axis=i;}}
 if(largest<.00001f)return 0;lo[3]=(float)kind;hi[3]=(float)axis;return 1;
}
#endif
