#ifndef BTW_WATCH_SKIES61_H
#define BTW_WATCH_SKIES61_H
/* Supplied8x8 DDS are analysis proxies of the user installed1024x1024 textures.
 * They provide Vapourmist tint only and are never deployed. The separate
 * Watch the Skies dome binds their ORIGINAL external paths in watch_sky63.h.
 * Vapourmist cloud alpha comes
 * from Vapourmist; this does not replace it with transparent Clear stubs.
 * HLSL sky-light/rim concepts are adapted in the single-sample GLSL path. */
static const float watch_sky_palette61[10][4]={
 {0.9545868f,0.9560662f,0.9720238f,0.1600000f},
 {0.9773284f,0.9759804f,0.9773284f,0.1600000f},
 {0.7985662f,0.7996201f,0.7985662f,0.0600000f},
 {0.7426961f,0.7404085f,0.7426961f,0.0600000f},
 {0.8026144f,0.7988971f,0.8026144f,0.0600000f},
 {0.7328554f,0.7315993f,0.7328554f,0.0600000f},
 {0.9088936f,0.9083683f,0.9088936f,0.0600000f},
 {0.8127027f,0.8124764f,0.8127027f,0.0600000f},
 {0.7840931f,0.7860049f,0.7840931f,0.1600000f},
 {0.6976511f,0.7130515f,0.6976511f,0.0600000f},
};
#endif
