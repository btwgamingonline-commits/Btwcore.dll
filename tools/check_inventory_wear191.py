"""Check equipment replay and item wear in the existing BTWCore code.

Run the native unit checks on Linux x86-64 with a C compiler. If --host is
provided, verify the Windows EXE fingerprint and byte ranges using pefile.
Use --reference-host to inspect the byte ranges in an older test fixture.
"""
from pathlib import Path
import argparse
import hashlib
import json
import re
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SKILLS = ROOT / 'source' / 'skills'


def function(source, name):
    start = re.search(r'(?m)^(?:static )?(?:unsigned )?\w+\s+' + name + r'\([^\n]*\)\s*\{', source)
    if not start:
        raise AssertionError(name)
    level = 1
    pos = start.end()
    while level:
        level += (source[pos] == '{') - (source[pos] == '}')
        pos += 1
    return source[start.start():pos]


def native_checks():
    wear = (SKILLS / 'boss_resources_combat84.h').read_text()
    remainder = re.search(r'(?m)^#define CELLREF_WEAR_REMAINDER_191 .+$', wear).group()
    pieces = [function(wear, name) for name in ('smith_wear_factor205','durability_debit191', 'durability_item191',
                                                 'BTWCombat_ItemWear191', 'BTWBoss_ArmorWear191',
                                                 'boss_disintegrate84')]
    pieces[3] = '__attribute__((ms_abi)) ' + pieces[3]
    pieces[4] = '__attribute__((ms_abi)) ' + pieces[4]
    program = r'''
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {void *mRef;void *mCell;void *mContainerStore;} PtrABI;
enum {SLOT_LEFT=17};
static int durabilityReady191;
static void *gLocalPlayer;
static unsigned gGameplayThread=1;
static int smithRank,playerInventory;
static unsigned GetCurrentThreadId(void) {return 1;}
static void *player_inventory(void *player, PtrABI *actor) {
    actor->mRef=player;
    return &playerInventory;
}
static int BTWSkills_LocalRank205(const PtrABI *actor,int classId,int node) {
    assert(classId==6 && node==8);
    return gLocalPlayer && actor->mRef==gLocalPlayer ? smithRank : 0;
}
static unsigned char (*bossDisintegrateOriginal84)(const PtrABI*,int,float);
static int BTWBoss_ArmorDamage84(const PtrABI *a,const PtrABI *item,int wear) {
    (void)item;
    return a->mRef ? 0 : wear;
}
static int BTWBoss_Resources84(const PtrABI *a) {return a->mRef != NULL;}
static void *actor_inventory(const PtrABI *a) {return (void*)a;}
static int left_armor_info(void *inv,int slot) {(void)inv;(void)slot;return 1;}
'''
    program += '\n' + remainder + '\n'
    program += '\n'.join(pieces) + '\n'
    program += r'''
extern int weapon_check(const PtrABI*,int,float);
extern int shield_check(const PtrABI*,int,float);
extern int armor_check(const PtrABI*,const PtrABI*,int,int);
static float observedSpellWear;
static int spellCalls;
static unsigned char disintegrate(const PtrABI *actor,int slot,float amount) {
    (void)actor;(void)slot;
    observedSpellWear=amount;
    ++spellCalls;
    return 1;
}
int main(void) {
    _Alignas(float) unsigned char itemA[0x10+CELLREF_WEAR_REMAINDER_191+4]={0};
    _Alignas(float) unsigned char itemB[sizeof(itemA)]={0};
    PtrABI a={itemA,0,0},b={itemB,0,0},player={0,0,0},boss={itemB,0,0};
    assert(weapon_check(&a,100,13.8f)==87);
    assert(shield_check(&b,100,13.8f)==87);
    assert(armor_check(&player,&a,100,13)==87);
    durabilityReady191=1;
    for(unsigned i=0;i<9;++i)assert(weapon_check(&a,100,1.f)==100);
    assert(shield_check(&b,100,1.f)==100);
    assert(armor_check(&player,&a,100,1)==99);
    assert(armor_check(&boss,&a,99,90)==99);
    assert(weapon_check(&b,100,9.f)==99);
    assert(armor_check(&player,&a,99,200)==79);
    assert(shield_check(&b,99,200.f)==79);
    assert(weapon_check(&a,79,99999.f)==0);
    assert(shield_check(&b,10,0.f)==10);
    puts("PASS native thunks preserve inputs and break at zero, share wear only per live item");

    float fraction=0.f;
    int loss=0,raw=0;
    for(int i=0;i<10000;i++) {
        int next=1+i%79;
        raw+=next;
        loss+=durability_debit191(&fraction,next,200000);
        assert(loss==raw/10);
    }
    assert(durability_debit191(&fraction,1.e40,30)==30 && fraction==0.f);
    fraction=NAN;
    assert(durability_debit191(&fraction,20.,10)==2 && fraction==0.f);
    float spellFraction=0;
    int spellDebit=0;
    for(int i=0;i<1000;i++)spellDebit+=durability_debit191(&spellFraction,.37,200);
    assert(spellDebit==37 && fabsf(spellFraction)<1.e-5f);
    bossDisintegrateOriginal84=disintegrate;
    assert(boss_disintegrate84(&player,SLOT_LEFT,25.f)==1 && spellCalls==1 && observedSpellWear==2.5f);
    assert(boss_disintegrate84(&boss,0,25.f)==1 && spellCalls==1);
    assert(boss_disintegrate84(&boss,SLOT_LEFT,35.f)==1 && spellCalls==2 && observedSpellWear==3.5f);
    durabilityReady191=0;
    assert(boss_disintegrate84(&player,SLOT_LEFT,25.f)==1 && observedSpellWear==25.f);
    puts("PASS 10000 variable hits, fractional magic, saturation, boss immunity and native fallback");

    _Alignas(float) unsigned char itemC[sizeof(itemA)]={0};
    gLocalPlayer=&playerInventory;
    PtrABI owned={itemC,0,&playerInventory}, smith={gLocalPlayer,0,0};
    durabilityReady191=1;
    for(smithRank=1;smithRank<=5;smithRank++){
        const int expected=90+2*smithRank;
        assert(weapon_check(&owned,100,100.f)==expected);
        assert(shield_check(&owned,100,100.f)==expected);
        assert(armor_check(&player,&owned,100,100)==expected);
        assert(weapon_check(&a,100,100.f)==90);
        const int calls=spellCalls;
        assert(boss_disintegrate84(&smith,SLOT_LEFT,100.f)==1);
        if(smithRank==5)assert(spellCalls==calls);
        else assert(spellCalls==calls+1 && fabsf(observedSpellWear-(100-expected))<1.e-5f);
    }
    puts("PASS smith ranks I-V reduce only owned weapon, shield, armor and Disintegrate wear");
}
'''
    assembly = r'''
.intel_syntax noprefix
.text
.globl weapon_check
weapon_check:
    sub rsp, 8
    movss xmm6, xmm0
    call BTWCombat_WeaponWearThunk191
    mov eax, esi
    add rsp, 8
    ret

.globl shield_check
shield_check:
    push rbp
    push rbx
    sub rsp, 0xd8
    mov rbp, rsp
    mov rax, [rdi]
    mov [rbp+0xa8], rax
    mov rax, [rdi+8]
    mov [rbp+0xb0], rax
    mov rax, [rdi+16]
    mov [rbp+0xb8], rax
    mov ebx, esi
    movss xmm6, xmm0
    call BTWCombat_ShieldWearThunk191
    mov eax, ebx
    add rsp, 0xd8
    pop rbx
    pop rbp
    ret

.globl armor_check
armor_check:
    push rbx
    sub rsp, 0x90
    mov rax, [rsi]
    mov [rsp+0x58], rax
    mov rax, [rsi+8]
    mov [rsp+0x60], rax
    mov rax, [rsi+16]
    mov [rsp+0x68], rax
    mov [rsp+0x70], ecx
    mov ebx, edx
    call BTWBoss_ArmorThunk84
    mov eax, ebx
    add rsp, 0x90
    pop rbx
    ret
.section .note.GNU-stack,"",@progbits
'''
    with tempfile.TemporaryDirectory(prefix='btw191-') as folder:
        tmp=Path(folder)
        (tmp/'tests.c').write_text(program)
        (tmp/'registers.S').write_text(assembly)
        exe=tmp/'test'
        subprocess.run(['cc','-O2','-Wall','-Wextra','-Werror',str(tmp/'tests.c'),str(tmp/'registers.S'),
                        str(SKILLS/'boss_armor84.S'),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)


def verify_host(host, reference):
    import pefile
    raw=host.read_bytes()
    digest=hashlib.sha256(raw).hexdigest()
    expected=''.join(re.findall(r'0x([0-9a-f]{2})', (ROOT/'source/integration/host_fingerprint.h').read_text()))
    assert reference or digest==expected, f'Expected ClassicGrid 190 SHA256 {expected} but found {digest}'
    pe=pefile.PE(data=raw)
    assert pe.FILE_HEADER.Machine==0x8664
    guards=[
        ('oblivion/drop_native.h','obl_drop_validate_equip',
         {'entry':0x3d5c10,'set':0x428d96,'clear':0x428dba}),
        ('skills/boss_resources_combat84.h','combat_install_durability191',
         {'weapon':0x39e5b1,'shield':0x39b161,'remainderRead':0x300a18,'remainderWrite':0x300a27,
          'cellRef':0x28f4b0,'shieldItem':0x39b153,'weaponItem':0x39e3fc}),
        ('skills/boss_resources_combat84.h','boss_resources_install84',
         {'armor':0x33f2e8,'wear':0x39e3d0,'disintegrate':0x3bfc50}),
    ]
    checked=[]
    for file,name,ranges in guards:
        body=function((ROOT/'source'/file).read_text(),name)
        for label,rva in ranges.items():
            data=re.search(r'\b'+label+r'\[\]\s*=\s*\{([^}]+)\}',body).group(1)
            wanted=bytes(int(v,0) for v in data.split(','))
            assert pe.get_data(rva,len(wanted))==wanted, f'{label} signature mismatch at 0x{rva:x}'
            checked.append(label)
    print(json.dumps({'scope':'reference PE only' if reference else 'exact ClassicGrid 190 PE, static only',
                      'host_sha256':digest,'expected_190':expected,'signatures':checked}))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--host',type=Path)
    parser.add_argument('--reference-host',action='store_true')
    parser.add_argument('--host-only',action='store_true',help='Only verify a specified Windows executable')
    args=parser.parse_args()
    if args.host_only and args.host is None:
        parser.error('--host-only requires --host')
    if not args.host_only:
        native_checks()
    if args.host:
        verify_host(args.host,args.reference_host)
