#ifndef BTW_CRAFT_TEXT186_H
#define BTW_CRAFT_TEXT186_H

#define BC_TEXT_LINE186 512u

static void bcSetCaption186(void *widget,const char *text){
    if(widget){
        BtwUiString caption=agBorrow80(text);
        agCaptionReplace90(widget,&caption);
    }
}

static size_t bcGlyphBytes186(const char *text,size_t size){
    const unsigned char *p=(const unsigned char *)text;
    if(size>=2&&p[0]=='#'){
        if(p[1]=='#')return 2;
        if(p[1]=='{'){
            for(size_t i=2;i<size&&i<96;i++)if(p[i]=='}')return i+1;
        }
    }
    size_t bytes=p[0]<0x80?1:(p[0]&0xe0)==0xc0?2:(p[0]&0xf0)==0xe0?3:(p[0]&0xf8)==0xf0?4:1;
    if(bytes>size)return 1;
    for(size_t i=1;i<bytes;i++)if((p[i]&0xc0)!=0x80)return 1;
    return bytes;
}

static AGSize126 bcMeasure186(void *measure,const char *text){
    bcSetCaption186(measure,text);
    AGSize126 size={0,0};
    if(agTextSize126){
        agTextSize126(measure,&size);
        if(size.w>=0&&size.h>0)return size;
    }
    for(size_t i=0,n=strlen(text);i<n;){
        size_t bytes=bcGlyphBytes186(text+i,n-i);
        size.w+=text[i]=='#'&&bytes>2?96:8;
        i+=bytes;
    }
    size.h=16;
    return size;
}

static void bcLocalize186(void *measure,char *text,size_t capacity){
    if(!agGetTextCaption192)return;
    bcSetCaption186(measure,text);
    const void *caption=agGetTextCaption192(measure);
    const BtwUiString *utf=caption?agUTF880(caption):0;
    if(!utf||utf->size>=capacity||utf->size>utf->capacity)return;
    const char *value=utf->capacity<16?utf->data.small:utf->data.heap;
    if(agReadable80(value,(size_t)utf->size+1))memcpy(text,value,(size_t)utf->size+1);
}

static const char *bcLineEnd186(const char *line){
    while(*line&&*line!='\r'&&*line!='\n')line++;
    return line;
}
static const char *bcNextLine186(const char *end){
    if(!*end)return end;
    return end+((*end=='\r'&&end[1]=='\n')?2:1);
}
static int bcWhitespace186(char c){return c==' '||c=='\t';}

/* TextBox displays explicit line breaks. Keep a UTF-8 glyph and any MyGUI
   escape/tag intact, even when a single word is wider than the text lane. */
static size_t bcFitLine186(void *measure,const char *text,size_t len,int width,char out[BC_TEXT_LINE186]){
    unsigned short ends[BC_TEXT_LINE186];
    size_t count=0,used=0;
    while(used<len){
        size_t bytes=bcGlyphBytes186(text+used,len-used);
        if(used+bytes>=BC_TEXT_LINE186)break;
        used+=bytes;
        ends[++count]=(unsigned short)used;
    }
    if(!used){out[0]=0;return 0;}
    memcpy(out,text,used);
    out[used]=0;
    size_t take=used;
    if(bcMeasure186(measure,out).w>width){
        size_t first=1,last=count;
        while(first<last){
            size_t mid=(first+last+1)/2;
            unsigned end=ends[mid];
            char saved=out[end];out[end]=0;
            int fits=bcMeasure186(measure,out).w<=width;
            out[end]=saved;
            if(fits)first=mid;
            else last=mid-1;
        }
        take=ends[first];
    }
    if(take<len&&!bcWhitespace186(text[take])){
        for(size_t i=count;i>1;i--){
            if(ends[i]<=take&&bcWhitespace186(text[ends[i]-1])){take=ends[i];break;}
        }
    }
    size_t visible=take;
    while(visible&&bcWhitespace186(text[visible-1]))visible--;
    out[visible]=0;
    while(take<len&&bcWhitespace186(text[take]))take++;
    return take;
}

static unsigned bcWrapCaption186(void *measure,const char *text,int width,char *out,size_t capacity){
    size_t used=0;
    unsigned rows=0;
    out[0]=0;
    for(const char *p=text;*p;){
        const char *end=bcLineEnd186(p);
        do{
            char line[BC_TEXT_LINE186];
            size_t consumed=bcFitLine186(measure,p,(size_t)(end-p),width,line);
            size_t bytes=strlen(line);
            if(used+bytes+(rows!=0)>=capacity)return rows;
            if(rows)out[used++]='\n';
            memcpy(out+used,line,bytes+1);
            used+=bytes;
            p+=consumed;
            rows++;
        }while(p<end);
        p=bcNextLine186(end);
    }
    return rows;
}

#endif
