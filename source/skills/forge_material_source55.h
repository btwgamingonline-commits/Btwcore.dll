#ifndef BTW_FORGE_MATERIAL_SOURCE55_H
#define BTW_FORGE_MATERIAL_SOURCE55_H
/* The native objects shader mixes *fog colour* into every fragment. With
 * additive cards that colour is then added to the framebuffer even at a
 * black texel. Attenuate emitted radiance instead. Keep the native computed
 * radial/linear fogValue, alpha test, UVs, lighting and shader permutations. */
#define FORGE_FOG_LINE55 "gl_FragData[0].xyz = mix(gl_FragData[0].xyz, gl_Fog.color.xyz, fogValue);"
#define FORGE_FOG_ALPHA55 "gl_FragData[0].xyz *= (1.0 - fogValue); /* BTWForgeFog55 SRC_ALPHA */"
#define FORGE_FOG_COLOR55 "gl_FragData[0].xyz *= gl_FragData[0].a * (1.0 - fogValue); /* BTWForgeFog55 DST_COLOR */"
static int forge_fragment55(char *out,size_t capacity,const char *source,size_t length,unsigned sourceBlend,unsigned destBlend){
 const char needle[]=FORGE_FOG_LINE55;
 const char *replacement=sourceBlend==0x302u?FORGE_FOG_ALPHA55:sourceBlend==0x306u?FORGE_FOG_COLOR55:0;
 size_t n=sizeof(needle)-1,at=(size_t)-1,count=0;
 if(!out||!source||!replacement||destBlend!=1u||length<n||length>524288u)return 0;
 for(size_t i=0;i+n<=length;i++)if(!memcmp(source+i,needle,n)){at=i;count++;}
 if(count!=1)return 0;
 size_t r=strlen(replacement),result=length-n+r;
 if(result>=capacity)return 0;
 memcpy(out,source,at);memcpy(out+at,replacement,r);memcpy(out+at+r,source+at+n,length-at-n);out[result]=0;
 return 1;
}
/* Native addEffect disables GL_LIGHTING for FFP effects. When this helper
 * has to generate their first Program, preserve that unlit RGB pipeline:
 * texture combiner output is modulated by interpolated vertex colour, not
 * weather/sun lighting. Existing generated native shader paths keep theirs. */
static int forge_unlit_fragment55(char *source,size_t capacity){
 const char needle[]="gl_FragData[0].xyz *= lighting;";
 const char replacement[]="gl_FragData[0].xyz *= passColor.xyz; /* BTWForgeUnlit55 */";
 size_t length=strlen(source),n=sizeof(needle)-1,r=sizeof(replacement)-1,at=(size_t)-1,count=0;
 for(size_t i=0;i+n<=length;i++)if(!memcmp(source+i,needle,n)){at=i;count++;}
 if(count!=1||length-n+r>=capacity)return 0;
 if(r>n){for(size_t i=length-at-n+1;i;i--)source[at+r+i-1]=source[at+n+i-1];}
 else {for(size_t i=0;i<=length-at-n;i++)source[at+r+i]=source[at+n+i];}
 memcpy(source+at,replacement,r);return 1;
}
#endif
