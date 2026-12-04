#ifndef BTW_WEATHER_CONFIG_H
#define BTW_WEATHER_CONFIG_H
typedef struct { int profile, relief, depth; } WeatherConfig;
static WeatherConfig weather_config(int profile,int relief,int depth) {
    WeatherConfig c;
    /* Unknown quality values fail to the native renderer, never to maximum. */
    c.profile=(profile>=-1&&profile<=2)?profile:-1;
    c.relief=relief<0?0:(relief>100?100:relief);
    c.depth=depth<0?0:(depth>100?100:depth);
    return c;
}
static unsigned weather_samples(int profile) {
    return profile==0?12u:profile==1?20u:profile==2?32u:0u;
}
static unsigned weather_light_samples(int profile){return profile==0?1u:profile==1?2u:profile==2?3u:0u;}
#endif
