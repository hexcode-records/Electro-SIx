/* SPDX-License-Identifier: GPL-3.0-only */
/* Format 11 adds two wavetable position envelopes per voice to the kit journal. */
#include <stddef.h>
#define ED_OWNER_MAGIC 0x364F4445u
#define ED_BANK_MAGIC 0x36424445u
#define ED_STORE_VERSION 1u
#define ED_BANK_VERSION 7u
#define ED_JOURNAL_VERSION 11u
#define ED_V9_NPARAM 40u
#define ED_V10_NPARAM 42u
#define ED_V8_PATTERN_BYTES offsetof(ed_patterns_t,track_length)
#define ED_JOURNAL_OWNER 0x384F4445u
#define ED_JOURNAL_MAGIC 0x384B4445u
#define ED_OWNER_ALL_UNITS 0x56414C38u
#define ED_UNIT 8192u
#define ED_UNITS 36u
#define ED_BANK_STRIDE (26u*4096u)
#define ED_STORE_SPAN (2u*ED_BANK_STRIDE)
#define ED_SIX_BASE (PROJ_BASE+20u*4096u)
#define ED_OLD_STRIDE (18u*4096u)
#define ED_PATTERN_BYTES (ED_USER_KITS*sizeof(ed_v7_patterns_t))
#define ED_PAYLOAD_BYTES (sizeof(ed_v7_bank_t)+ED_PATTERN_BYTES)
static uint32_t ed_copy_offset(uint32_t copy) {return copy*ED_BANK_STRIDE;}
typedef struct {uint16_t used;ed_kit_t kit[ED_USER_KITS];} ed_bank_t;
typedef struct {char name[ED_KIT_NAME];uint8_t voice[ED_NVOICE][ED_V9_NPARAM];uint8_t master;} ed_v9_kit_t;
typedef struct {char name[ED_KIT_NAME];uint8_t voice[ED_NVOICE][ED_V10_NPARAM];uint8_t master;} ed_v10_kit_t;
typedef struct {uint16_t used;ed_v9_kit_t kit[ED_USER_KITS];} ed_v7_bank_t;
typedef struct {uint8_t count;ed_pattern_t pattern[16];} ed_v7_patterns_t;
typedef struct {uint32_t magic,version,base,copy,board,r0,r1,crc;} ed_owner_t;
typedef struct {uint32_t magic,version,nparam,len,seq,crc,voices,hcrc;} ed_bank_head_t;
_Static_assert(ED_PAYLOAD_BYTES+256<=ED_BANK_STRIDE,"six-track A/B capacity");
_Static_assert(ED_WT_POSITION==ED_V9_NPARAM,"v9 voice prefix");
_Static_assert(ED_WT_ATTACK==ED_V10_NPARAM,"v10 voice prefix");
_Static_assert(ED_SIX_BASE+ED_STORE_SPAN<=PROJ_BASE+PROJ_SLOT*PROJ_NPHYS,"flash bounds");
_Static_assert(ED_UNITS*ED_UNIT<=PROJ_SLOT*PROJ_NPHYS && ED_UNITS%2==0 && ED_UNITS<64,"journal bounds and alignment");
_Static_assert(sizeof(ed_kit_t)+sizeof(ed_patterns_t)+256<=2u*ED_UNIT,"journal record capacity");
static ed_bank_t ed_user_bank;
static ed_v7_bank_t ed_candidate_bank;
static uint32_t ed_store_base,ed_store_seq,ed_store_version;
static int ed_store_active=-1;
static uint8_t ed_store_scanned;
static uint32_t ed_old_base,ed_old_version;
static int ed_old_active=-1;
typedef struct {char name[ED_KIT_NAME];uint8_t voice[4][ED_V9_NPARAM];uint8_t master;} ed_old_kit_t;
typedef struct {uint16_t used;ed_old_kit_t kit[ED_USER_KITS];} ed_old_bank_t;
typedef struct {uint8_t length,swing,velocity[4][64];} ed_old_pattern_t;
typedef struct {uint8_t count;ed_old_pattern_t pattern[16];} ed_old_patterns_t;
#define ED_OLD_PAYLOAD (sizeof(ed_old_bank_t)+ED_USER_KITS*sizeof(ed_old_patterns_t))
static uint32_t ed_old_copy_offset(uint32_t copy) {return copy==2 ? 4096u : copy*ED_OLD_STRIDE;}
static void ed_import_kit(ed_kit_t *kit,const char *name,uint8_t master,const void *voices,uint32_t count,uint32_t params)
{
    uint32_t t;
    const uint8_t *voice=voices;
    memcpy(kit->name,name,ED_KIT_NAME);kit->master=master;
    for(t=0;t<ED_NVOICE;++t) {
        const uint8_t *source=t<count ? voice+t*params : ed_factory[0].voice[t];
        memcpy(kit->voice[t],source,params);
        memcpy(kit->voice[t]+params,ed_defaults+params,ED_NPARAM-params);
    }
}
static int ed_old_owner_read(uint32_t base,uint32_t copy)
{
    ed_owner_t h;
    if(st_read(base+ed_old_copy_offset(copy),&h,sizeof h))return 0;
    return h.magic==0x4F4B4445u && h.version==1 && h.base==base && h.copy==(copy==2 ? 1u : copy) &&
        h.board==0x464D3100u && h.crc==st_crc32(&h,sizeof h-4);
}
static int ed_old_bank_read(uint32_t base,uint32_t copy,ed_bank_head_t *head,ed_old_bank_t *bank)
{
    uint32_t t;
    if(!ed_old_owner_read(base,copy) || st_read(base+ed_old_copy_offset(copy)+32,head,sizeof *head))return -1;
    if(head->magic!=0x424B4445u || (head->version<1u || head->version>6u) ||
       (head->version>=4u && base+(2u*ED_OLD_STRIDE)>PROJ_BASE+PROJ_SLOT*PROJ_NPHYS) ||
       head->voices!=4u || head->hcrc!=st_crc32(head,sizeof *head-4))return -1;
    if(!((head->version>=4u && head->nparam==ED_V9_NPARAM && head->len==ED_OLD_PAYLOAD && copy!=2) ||
         (head->version<4u && head->nparam==ED_V9_NPARAM && head->len==sizeof *bank) ||
         (head->version<4u && head->nparam==31 && head->len==2386)))return -1;
    memset(bank,0,sizeof *bank);
    {
        uint8_t data[256];uint32_t off,c=0xffffffffu;
        for(off=0;off<head->len;off+=sizeof data) {
            uint32_t n=head->len-off;if(n>sizeof data)n=sizeof data;
            if(st_read(base+ed_old_copy_offset(copy)+256+off,data,n))return -1;
            c=st_crc32_add(c,data,n);
        }
        if(head->crc!=~c)return -1;
    }
    if(st_read(base+ed_old_copy_offset(copy)+256,bank,head->nparam==31 ? 2386u : sizeof *bank))return -1;
    if(head->nparam==31) {
        /* Grow records backwards, through a single temporary kit, after checking old CRC. */
        int32_t index;
        for(index=ED_USER_KITS-1;index>=0;--index) {
            const uint8_t *old=(const uint8_t *)bank+2+(uint32_t)index*149;
            ed_old_kit_t kit;uint32_t voice;
            memcpy(kit.name,old,ED_KIT_NAME);kit.master=old[148];
            for(voice=0;voice<4u;++voice) {
                memcpy(kit.voice[voice],ed_defaults,ED_V9_NPARAM);
                memcpy(kit.voice[voice],old+ED_KIT_NAME+voice*31,31);
            }
            memcpy(&bank->kit[index],&kit,sizeof kit);
        }
    }
    if(head->version<3u) {
        uint32_t voice;
        for(t=0;t<ED_USER_KITS;++t)if(bank->used&(1u<<t))for(voice=0;voice<4u;++voice) {
            uint8_t *p=bank->kit[t].voice[voice];
            if(p[ED_FILTER_SOURCE]>=2)p[ED_FILTER_SOURCE]=ED_FILTER_ALL;
            if(head->nparam==40)p[ED_STEREO2]=0; /* Old 40-byte kits targeted the removed Noise3. */
            memcpy(p+ED_CRUSH_BITS,ed_defaults+ED_CRUSH_BITS,ED_SYNC-ED_CRUSH_BITS);
            /* Old sync at index 39 survives; 31-byte kits already default it to FREE. */
        }
    }
    if(head->version<5u)for(t=0;t<ED_USER_KITS;++t) {
        uint32_t v;for(v=0;v<4u;++v)bank->kit[t].voice[v][ED_MIDI_CHANNEL]=9;
    }
    if(head->version<6u)for(t=0;t<ED_USER_KITS;++t) {
        uint32_t v;for(v=0;v<4u;++v)bank->kit[t].voice[v][ED_TUNE]=12;
    }
    for(t=0;t<ED_USER_KITS;++t)if(bank->used&(1u<<t)) {
        const ed_old_kit_t *old=&bank->kit[t];ed_kit_t kit;
        ed_import_kit(&kit,old->name,old->master,&old->voice,4,ED_V9_NPARAM);
        if(!ed_kit_valid(&kit))return -1;
    }
    return 0;
}

static int ed_owner_read(uint32_t base,uint32_t copy)
{
    ed_owner_t h;
    if(copy>1 || base!=ED_SIX_BASE || st_read(base+ed_copy_offset(copy),&h,sizeof h))return 0;
    return h.magic==ED_OWNER_MAGIC && h.version==1 && h.base==base && h.copy==copy &&
        h.board==0x464D3100u && h.crc==st_crc32(&h,sizeof h-4);
}
static int ed_bank_read(uint32_t base,uint32_t copy,ed_bank_head_t *head,ed_v7_bank_t *bank)
{
    uint32_t off,c=0xffffffffu,t;uint8_t data[256];
    if(!ed_owner_read(base,copy) || st_read(base+ed_copy_offset(copy)+32,head,sizeof *head))return -1;
    if(head->magic!=ED_BANK_MAGIC || head->version!=ED_BANK_VERSION || head->voices!=ED_NVOICE ||
       head->nparam!=ED_V9_NPARAM || head->len!=ED_PAYLOAD_BYTES || head->hcrc!=st_crc32(head,sizeof *head-4))return -1;
    for(off=0;off<head->len;off+=sizeof data) {
        uint32_t n=head->len-off;if(n>sizeof data)n=sizeof data;
        if(st_read(base+ed_copy_offset(copy)+256+off,data,n))return -1;
        c=st_crc32_add(c,data,n);
    }
    if(head->crc!=~c || st_read(base+ed_copy_offset(copy)+256,bank,sizeof *bank))return -1;
    for(t=0;t<ED_USER_KITS;++t)if(bank->used&(1u<<t)) {
        const ed_v9_kit_t *old=&bank->kit[t];ed_kit_t kit;
        ed_import_kit(&kit,old->name,old->master,&old->voice,ED_NVOICE,ED_V9_NPARAM);
        if(!ed_kit_valid(&kit))return -1;
    }
    return 0;
}
static void ed_legacy_scan(void)
{
    uint32_t slot,copy,t;ed_bank_head_t h;
    ed_store_base=ED_SIX_BASE;ed_store_seq=ed_store_version=0;ed_store_active=-1;
    ed_old_base=ed_old_version=0;ed_old_active=-1;
    memset(&ed_user_bank,0,sizeof ed_user_bank);
    if(!flash_ok)return;
    for(copy=0;copy<2;++copy)if(!ed_bank_read(ED_SIX_BASE,copy,&h,&ed_candidate_bank) &&
       (ed_store_active<0 || (h.seq!=ed_store_seq && h.seq-ed_store_seq<0x80000000u))) {
        ed_user_bank.used=ed_candidate_bank.used;
        for(t=0;t<ED_USER_KITS;++t)if(ed_user_bank.used&(1u<<t)) {
            const ed_v9_kit_t *old=&ed_candidate_bank.kit[t];
            ed_import_kit(&ed_user_bank.kit[t],old->name,old->master,&old->voice,ED_NVOICE,ED_V9_NPARAM);
        }
        ed_store_seq=h.seq;ed_store_active=(int)copy;ed_store_version=h.version;
    }
    if(ed_store_active>=0)return;
    /* Old payloads stay read-only; conversion occurs in RAM, all 16 kits. */
    for(slot=0;slot<PROJ_NPHYS;++slot) {
        uint32_t base=PROJ_BASE+slot*PROJ_SLOT;
        for(copy=0;copy<3;++copy) {
            ed_old_bank_t old;
            if(ed_old_bank_read(base,copy,&h,&old) ||
               (ed_old_active>=0 && (h.seq==ed_store_seq || h.seq-ed_store_seq>=0x80000000u)))continue;
            ed_old_base=base;ed_old_active=(int)copy;ed_old_version=h.version;ed_store_seq=h.seq;ed_store_version=h.version;
            ed_user_bank.used=old.used;
            for(t=0;t<ED_USER_KITS;++t) {
                const ed_old_kit_t *stored=&old.kit[t];
                ed_import_kit(&ed_user_bank.kit[t],stored->name,stored->master,&stored->voice,4,ED_V9_NPARAM);
            }
        }
        if(ed_old_active>=0)return;
    }
}
static int ed_legacy_patterns(uint32_t slot,ed_patterns_t *out)
{
    memset(out,0,sizeof *out);
    if(ed_store_active>=0)return st_read(ed_store_base+ed_copy_offset((uint32_t)ed_store_active)+256+sizeof(ed_v7_bank_t)+slot*sizeof(ed_v7_patterns_t),out,sizeof(ed_v7_patterns_t));
    if(ed_old_active>=0 && ed_old_version>=4) {
        uint32_t n;ed_old_patterns_t old;
        if(st_read(ed_old_base+ed_old_copy_offset((uint32_t)ed_old_active)+256+sizeof(ed_old_bank_t)+slot*sizeof old,&old,sizeof old))return -1;
        if(old.count>16)return -1;
        out->count=old.count;
        for(n=0;n<old.count;++n) {
            out->pattern[n].length=old.pattern[n].length;out->pattern[n].swing=old.pattern[n].swing;
            memcpy(out->pattern[n].velocity,old.pattern[n].velocity,sizeof old.pattern[n].velocity);
        }
    }
    return 0;
}

/* Two-sector migration records keep the source bank intact until every kit is committed.
 * Normal records occupy four sectors. 18 positions leave two spare positions at capacity.
 * Owner is written first, payload next, CRC-protected commit header LAST. */
typedef struct {uint32_t magic,version,slot,seq,len,crc,complete,hcrc;} ed_record_t;
static int8_t ed_record_unit[ED_USER_KITS];
static uint32_t ed_record_seq[ED_USER_KITS],ed_record_len[ED_USER_KITS];
static uint16_t ed_record_kit_bytes[ED_USER_KITS];
static uint64_t ed_owned_units,ed_journal_units,ed_live_units,ed_legacy_units;
static uint8_t ed_journal_complete,ed_journal_owned;
static uint32_t ed_unit_address(uint32_t u) {return PROJ_BASE+u*ED_UNIT;}
static uint64_t ed_extent(uint32_t base,uint32_t length)
{
    uint32_t u;uint64_t mask=0;
    for(u=0;u<ED_UNITS;++u)if(ed_unit_address(u)<base+length && ed_unit_address(u)+ED_UNIT>base)mask|=(uint64_t)1<<u;
    return mask;
}
static int ed_record_owner(uint32_t u,ed_owner_t *o)
{
    if(st_read(ed_unit_address(u),o,sizeof *o))return 0;
    return o->magic==ED_JOURNAL_OWNER && o->version==8 && o->base==PROJ_BASE && o->copy==u &&
        o->board==0x464D3100u && (o->r0==1 || (o->r0==2 && !(u&1))) && u+o->r0<=ED_UNITS && o->crc==st_crc32(o,sizeof *o-4);
}
static uint32_t ed_record_kit_size(uint32_t version)
{
    if(version<=9)return sizeof(ed_v9_kit_t);
    if(version==10)return sizeof(ed_v10_kit_t);
    return sizeof(ed_kit_t);
}
static int ed_record_read(uint32_t u,ed_record_t *h,ed_kit_t *kit)
{
    ed_owner_t o;uint8_t data[256];uint32_t off,c=0xffffffffu,pattern_bytes,kit_bytes;
    if(!ed_record_owner(u,&o) || st_read(ed_unit_address(u)+32,h,sizeof *h))return -1;
    if(h->version==8)pattern_bytes=o.r0==1 ? sizeof(ed_v7_patterns_t) : ED_V8_PATTERN_BYTES;
    else if(h->version>=9 && h->version<=ED_JOURNAL_VERSION && o.r0==2)pattern_bytes=sizeof(ed_patterns_t);
    else return -1;
    kit_bytes=ed_record_kit_size(h->version);
    if(h->magic!=ED_JOURNAL_MAGIC || h->slot>=ED_USER_KITS || h->complete>1 ||
       h->len!=kit_bytes+pattern_bytes ||
       h->hcrc!=st_crc32(h,sizeof *h-4))return -1;
    for(off=0;off<h->len;off+=sizeof data) {
        uint32_t n=h->len-off;if(n>sizeof data)n=sizeof data;
        if(st_read(ed_unit_address(u)+256+off,data,n))return -1;
        c=st_crc32_add(c,data,n);
    }
    if(h->crc!=~c)return -1;
    if(h->version<=9) {
        ed_v9_kit_t old;
        if(st_read(ed_unit_address(u)+256,&old,sizeof old))return -1;
        ed_import_kit(kit,old.name,old.master,&old.voice,ED_NVOICE,ED_V9_NPARAM);
    } else if(h->version==10) {
        ed_v10_kit_t old;
        if(st_read(ed_unit_address(u)+256,&old,sizeof old))return -1;
        ed_import_kit(kit,old.name,old.master,&old.voice,ED_NVOICE,ED_V10_NPARAM);
    } else if(st_read(ed_unit_address(u)+256,kit,sizeof *kit))return -1;
    return ed_kit_valid(kit) ? 0 : -1;
}
static void ed_store_scan(void)
{
    uint32_t u,k,journal_version=0;ed_record_t h;ed_owner_t owner;ed_kit_t kit;
    if(ed_store_scanned)return;
    ed_store_scanned=1;ed_journal_complete=ed_journal_owned=0;
    ed_owned_units=ed_journal_units=ed_live_units=ed_legacy_units=0;
    memset(ed_record_unit,-1,sizeof ed_record_unit);memset(ed_record_seq,0,sizeof ed_record_seq);
    /* Check journal first: completed migration permits reuse of the entire old extent. */
    if(flash_ok)for(u=0;u<ED_UNITS;++u) {
        if(ed_record_owner(u,&owner)) {
            ed_journal_units|=ed_extent(ed_unit_address(u),owner.r0*ED_UNIT);
            if(owner.r1==ED_OWNER_ALL_UNITS)ed_journal_owned=1;
        }
        if(!ed_record_read(u,&h,&kit) && h.complete && h.version>journal_version)journal_version=h.version;
    }
    ed_owned_units=ed_journal_units;ed_journal_complete=journal_version!=0;
    if(!ed_journal_complete) {
        ed_legacy_scan();
        /* Recognize only CRC-validated legacy extents, never foreign project data. */
        for(u=0;u<2;++u) {ed_bank_head_t bh;
            if(!ed_bank_read(ED_SIX_BASE,u,&bh,&ed_candidate_bank))ed_owned_units|=ed_extent(ED_SIX_BASE+ed_copy_offset(u),ED_BANK_STRIDE);
        }
        if(ed_store_active>=0)ed_legacy_units=ed_extent(ED_SIX_BASE+ed_copy_offset((uint32_t)ed_store_active),ED_BANK_STRIDE);
        else if(ed_old_active>=0) {
            ed_legacy_units=ed_extent(ed_old_base+ed_old_copy_offset((uint32_t)ed_old_active),ed_old_version>=4 ? ED_OLD_STRIDE : 4096u);
            for(u=0;u<3;++u) {ed_bank_head_t bh;ed_old_bank_t old;
                if(!ed_old_bank_read(ed_old_base,u,&bh,&old))ed_owned_units|=ed_extent(ed_old_base+ed_old_copy_offset(u),bh.version>=4 ? ED_OLD_STRIDE : 4096u);
            }
        }
    } else {
        memset(&ed_user_bank,0,sizeof ed_user_bank);ed_store_active=ed_old_active=-1;ed_store_seq=0;
        ed_store_version=journal_version;
    }
    if(!flash_ok)return;
    for(u=0;u<ED_UNITS;++u)if(!ed_record_read(u,&h,&kit)) {
        k=h.slot;
        if(ed_record_unit[k]>=0 && (h.seq==ed_record_seq[k] || h.seq-ed_record_seq[k]>=0x80000000u))continue;
        ed_record_unit[k]=(int8_t)u;ed_record_seq[k]=h.seq;ed_record_len[k]=h.len;
        ed_record_kit_bytes[k]=(uint16_t)ed_record_kit_size(h.version);
        ed_user_bank.kit[k]=kit;ed_user_bank.used|=(uint16_t)(1u<<k);
    }
    for(k=0;k<ED_USER_KITS;++k)if(ed_record_unit[k]>=0)ed_live_units|=ed_extent(ed_unit_address((uint32_t)ed_record_unit[k]),ed_record_len[k]+256);
}
static int ed_read_patterns(uint32_t slot,ed_patterns_t *out)
{
    if(ed_record_unit[slot]<0)return ed_legacy_patterns(slot,out);
    memset(out,0,sizeof *out);
    uint32_t kit_bytes=ed_record_kit_bytes[slot];
    return st_read(ed_unit_address((uint32_t)ed_record_unit[slot])+256+kit_bytes,out,ed_record_len[slot]-kit_bytes);
}
typedef struct {uint64_t units;int claim_all;} ed_save_space_t;

static int ed_blank_unit(uint32_t unit)
{
    uint8_t data[256];
    for(uint32_t off=0;off<ED_UNIT;off+=sizeof data) {
        if(st_read(ed_unit_address(unit)+off,data,sizeof data))return -1;
        for(uint32_t i=0;i<sizeof data;++i)if(data[i]!=255)return 0;
    }
    return 1;
}

static int ed_save_space(ed_save_space_t *space)
{
    int migrating=!ed_journal_complete && (ed_store_active>=0 || ed_old_active>=0);
    space->units=ed_journal_units;space->claim_all=migrating;
    /* Earlier exclusive journals have a persisted claim over this partition. */
    if(ed_journal_owned)return 0;
    for(uint32_t u=0;u<ED_UNITS;++u) {
        uint64_t bit=(uint64_t)1<<u,pair=(uint64_t)3<<(u&~1u);
        /* An ordinary save only needs the next free four sectors. */
        if(!migrating && (ed_live_units&pair))continue;
        if(!(ed_owned_units&bit)) {
            int blank=ed_blank_unit(u);
            if(blank<0)return blank;
            if(blank)space->units|=bit;
            else space->claim_all=0;
        }
        if(!migrating && (u&1u) && (space->units&pair)==pair)return 0;
    }
    return 0;
}
static int ed_record_write(uint32_t slot,const ed_kit_t *kit,uint32_t compact,uint32_t complete,const ed_save_space_t *space)
{
    uint32_t u,units=compact ? 1u : 2u,off,base,c=0xffffffffu;
    uint64_t blocked=ed_live_units|(ed_journal_complete ? 0 : ed_legacy_units),mask=0;
    ed_owner_t owner;ed_record_t h,verify;ed_kit_t verify_kit;int rc=0;
    ed_v9_kit_t old;
    const uint8_t *kit_data=(const uint8_t *)kit;
    uint32_t kit_bytes=sizeof *kit;
    if(compact) {
        memcpy(old.name,kit->name,sizeof old.name);old.master=kit->master;
        for(u=0;u<ED_NVOICE;++u)memcpy(old.voice[u],kit->voice[u],ED_V9_NPARAM);
        kit_data=(const uint8_t *)&old;kit_bytes=sizeof old;
    }
    for(u=0;u+units<=ED_UNITS;u+=units) {
        mask=ed_extent(ed_unit_address(u),units*ED_UNIT);
        if(!(mask&blocked) && (ed_journal_owned || (mask&space->units)==mask))break;
    }
    if(u+units>ED_UNITS)return -2;
    base=ed_unit_address(u);
    memset(&owner,0,sizeof owner);owner.magic=ED_JOURNAL_OWNER;owner.version=8;owner.base=PROJ_BASE;
    owner.copy=u;owner.board=0x464D3100u;owner.r0=units;
    owner.r1=ed_journal_owned || space->claim_all ? ED_OWNER_ALL_UNITS : 0;
    owner.crc=st_crc32(&owner,sizeof owner-4);
    memset(&h,0,sizeof h);h.magic=ED_JOURNAL_MAGIC;h.version=compact ? 8 : ED_JOURNAL_VERSION;h.slot=slot;h.seq=ed_record_seq[slot]+1;
    h.len=kit_bytes+(compact ? sizeof(ed_v7_patterns_t) : sizeof(ed_patterns_t));h.complete=complete;
    /* Erase the owner sector last so a torn erase remains recognizable. */
    for(off=4096;off<units*ED_UNIT && !rc;off+=4096)rc=st_erase(base+off);
    if(!rc)rc=st_erase(base);
    if(!rc) {
        rc=st_prog(base,&owner,sizeof owner);
        if(!rc) {
            ed_owned_units|=mask;ed_journal_units|=mask;
            if(owner.r1==ED_OWNER_ALL_UNITS)ed_journal_owned=1;
        }
    }
    for(off=0;off<h.len && !rc;off+=256) {
        uint8_t data[256];uint32_t j,n=h.len-off;if(n>256)n=256;
        for(j=0;j<n;++j) {uint32_t pos=off+j;
            data[j]=pos<kit_bytes ? kit_data[pos] : ((const uint8_t *)&ed_pending_patterns)[pos-kit_bytes];}
        rc=st_prog(base+256+off,data,n);c=st_crc32_add(c,data,n);
    }
    h.crc=~c;h.hcrc=st_crc32(&h,sizeof h-4);
    if(!rc)rc=st_prog(base+32,&h,sizeof h);
    if(!rc && (ed_record_read(u,&verify,&verify_kit) || memcmp(&h,&verify,sizeof h) || memcmp(kit,&verify_kit,sizeof *kit)))rc=-8;
    if(!rc) {
        ed_record_unit[slot]=(int8_t)u;ed_record_seq[slot]=h.seq;ed_record_len[slot]=h.len;
        ed_record_kit_bytes[slot]=(uint16_t)kit_bytes;
        ed_user_bank.kit[slot]=*kit;ed_user_bank.used|=(uint16_t)(1u<<slot);
        ed_live_units=0;
        for(u=0;u<ED_USER_KITS;++u)if(ed_record_unit[u]>=0)ed_live_units|=ed_extent(ed_unit_address((uint32_t)ed_record_unit[u]),ed_record_len[u]+256);
        if(complete) {ed_journal_complete=1;ed_legacy_units=0;ed_store_version=h.version;}
    }
    return rc;
}
/* Preserve every occupied legacy slot before allowing its source bank to be reclaimed. */
static int ed_migrate(ed_save_space_t space)
{
    uint32_t k,last=ED_USER_KITS,missing=0;
    if(ed_journal_complete)return 0;
    for(k=0;k<ED_USER_KITS;++k)if((ed_user_bank.used&(1u<<k)) && ed_record_unit[k]<0) {last=k;++missing;}
    if(last==ED_USER_KITS)return 0;
    if(!ed_journal_owned && !space.claim_all) {
        /* Fit the migration and reserve one aligned full record for the save.
         * Keep both legacy extents recognizable across an interrupted migration. */
        uint64_t free=space.units&~(ed_live_units|ed_legacy_units),reserve=0;
        for(uint32_t u=0;u<ED_UNITS;u+=2) {
            uint64_t pair=(uint64_t)3<<u;
            if((free&pair)==pair) {reserve=pair;break;}
        }
        free&=~reserve;
        while(free && missing) {free&=free-1;--missing;}
        if(!reserve || missing)return -2;
        space.units&=~reserve;
    }
    for(k=0;k<ED_USER_KITS;++k)if((ed_user_bank.used&(1u<<k)) && ed_record_unit[k]<0) {
        if(ed_legacy_patterns(k,&ed_pending_patterns))return -7;
        int rc=ed_record_write(k,&ed_user_bank.kit[k],1,k==last,&space);if(rc)return rc;
    }
    return 0;
}
static int ed_user_exists(uint32_t slot)
{
    ed_store_scan();return slot<ED_USER_KITS && (ed_user_bank.used&(1u<<slot));
}
static int ed_kit_load(uint32_t index)
{
    ed_store_scan();
    if(index<ED_FACTORY_COUNT)return ed_request_kit(&ed_factory[index]);
    index-=ED_FACTORY_COUNT;
    if(!ed_user_exists(index))return -3;
    if(ed_load_pending)return -1;
    if(ed_read_patterns(index,&ed_pending_patterns))return -7;
    if(ed_pending_patterns.count && !ed_patterns_valid(&ed_pending_patterns))return -7;
    ed_patterns_pending=ed_pending_patterns.count!=0;
    if(ed_request_kit(&ed_user_bank.kit[index])) {ed_patterns_pending=0;return -1;}
    return 0;
}
static int ed_kit_save(uint32_t slot)
{
    ed_kit_t kit;ed_save_space_t space;uint32_t t,p;int rc;
    ed_store_scan();
    if(slot>=ED_USER_KITS || !flash_ok || data_locked)return -4;
    if(sq.running)return -5;
    if(ed_load_pending)return -6;
    for(t=0;t<ED_NVOICE;++t)for(p=0;p<ED_NPARAM;++p)kit.voice[t][p]=ed_control[t][p];
    memcpy(kit.name,ed_current_kit_name,ED_KIT_NAME);kit.master=ed_master;
    if(!ed_kit_valid(&kit))return -7;
    flash_hush();
    rc=ed_save_space(&space);
    if(!rc)rc=ed_migrate(space);
    if(!rc) {ed_patterns_capture(&ed_pending_patterns);rc=ed_record_write(slot,&kit,0,1,&space);}
    flash_unhush();
    if(rc) {ed_store_scanned=0;ed_store_scan();}
    return rc;
}
