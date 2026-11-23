#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    union { char small[16]; const char *heap; } data;
    size_t size,capacity;
} NativeString;
static int readable(const void *p,size_t len){(void)len;return p!=NULL;}
static const char *sf_native_string_data(const NativeString *s){
    if(!s||s->size>s->capacity)return NULL;
    return s->capacity<16?s->data.small:s->data.heap;
}
#include "../source/skills/sign_view136.h"

typedef struct { int type; char reserved[12]; NativeString id,title; } Record;
typedef struct Node {
    struct Node *left,*parent,*right;
    unsigned char color,nil,reserved[6];
    const Record *record;
} Node;
typedef struct { char reserved[16]; Node *root; size_t count; } SpellMap;
_Static_assert(offsetof(Record,id)==0x10&&offsetof(Record,title)==0x30,"ESM Spell ABI");
_Static_assert(offsetof(Node,nil)==0x19&&offsetof(Node,record)==0x20,"MSVC map node ABI");
_Static_assert(offsetof(SpellMap,root)==0x10&&offsetof(SpellMap,count)==0x18,"MSVC spell map ABI");

static NativeString native(const char *s){
    NativeString n={0};
    n.size=strlen(s);
    if(n.size<16){memcpy(n.data.small,s,n.size+1);n.capacity=15;}
    else{n.data.heap=s;n.capacity=n.size;}
    return n;
}
static void test_parser(void){
    SfSign136 best={0},candidate={0};
    assert(sign_parse136("  Созвездия: Лев_5 ",&best));
    assert(best.rank==5&&!strcmp(best.label,"Лев"));
    const char *obsolete[]={"Знак.Лев","знак.лев_0","sign.ЛЕВ_iv","созвездие_лев_1"};
    for(size_t i=0;i<sizeof(obsolete)/sizeof(*obsolete);i++){
        assert(sign_parse136(obsolete[i],&candidate));
        assert(sign_obsolete194(&candidate,&best)&&sign_better136(&best,&candidate));
    }
    assert(sign_parse136("sign.Луна_0",&candidate)&&!sign_obsolete194(&candidate,&best));
    assert(sign_parse136("знак.лев_V",&candidate)&&!sign_obsolete194(&candidate,&best));
    assert(sign_parse136("O_Constellation_0",&candidate)&&candidate.rank==0);
    assert(!sign_parse136("Знак.лев_VI",&candidate));
    assert(!sign_parse136("ring_sign.лев_0",&candidate));
}
static void test_spell_map(void){
    Record book[]={
        {1,{0},native("знак.Лев_0"),native("Начальное созвездие")},
        {1,{0},native("созвездия.лев_5"),native("Улучшение")},
        {1,{0},native("развей_звёзды"),native("Знак: ЛЕВ_III")},
        {5,{0},native("знак.Луна"),native("Луна")},
        {0,{0},native("firebolt"),native("Знак.Лев")},
    };
    Node head={.nil=1},nodes[5];
    head.left=&nodes[0];head.parent=&nodes[0];head.right=&nodes[4];
    for(size_t i=0;i<5;i++){
        nodes[i]=(Node){.left=&head,.parent=i?&nodes[i-1]:&head,
                        .right=i<4?&nodes[i+1]:&head,.record=&book[i]};
    }
    SpellMap spells={{0},&head,5};
    SfSignRecords194 records={0};
    SfSign136 best={0};
    assert(sign_scan136(&spells,&best,&records)&&records.count==4&&best.rank==5);
    unsigned pruned=0;
    for(unsigned i=0;i<records.count;i++){
        SfSign136 candidate;
        assert(sign_record136(records.records[i],&candidate));
        if(sign_obsolete194(&candidate,&best))pruned++;
    }
    assert(pruned==2); /* base and lower title alias; keep V, other sign and firebolt */
    spells.count=4;records.count=0;
    assert(!sign_scan136(&spells,&best,&records)); /* caller must refuse to edit */
}
int main(void){
    test_parser();
    test_spell_map();
    puts("PASS runtime sign parser, live MSVC map traversal, lower-rank filtering and malformed-map rejection");
    return 0;
}
