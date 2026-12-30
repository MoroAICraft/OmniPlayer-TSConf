#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "host.h"
#include "transport.h"
#define true 1
#define false 0
#define master 0xa0
#define slave 0xb0
#define VIEW_HEIGHT 10       /* РЎРєРѕР»СЊРєРѕ С‚СЂРµРєРѕРІ РѕРґРЅРѕРІСЂРµРјРµРЅРЅРѕ РІРёРґРЅРѕ РІ РѕРєРЅРµ */


struct params
{
    unsigned char current_track;
    unsigned char is_playing;
    unsigned char is_paused;

} set;

struct coordinates
{
    unsigned char winX;
    unsigned char winY;
    unsigned char winW;
    unsigned char winH;
    unsigned char color;
} winPos;

struct coordinates statPos;

/* РЎС‚СЂСѓРєС‚СѓСЂР° РѕРїРёСЃР°РЅРёСЏ РѕРґРЅРѕРіРѕ С‚СЂРµРєР° РІ TOC */
typedef struct
{
    unsigned char reserved1;
    unsigned char control_adr;  /* CONTROL bit 2: DATA, low nibble; ADR is high nibble. */
    unsigned char track_number; /* РќРѕРјРµСЂ С‚СЂРµРєР° */
    unsigned char reserved2;
    unsigned char reserved3; /* Р—Р°СЂРµР·РµСЂРІРёСЂРѕРІР°РЅРѕ */
    unsigned char m;         /* РњРёРЅСѓС‚С‹ */
    unsigned char s;         /* РЎРµРєСѓРЅРґС‹ */
    unsigned char f;         /* Р¤СЂРµР№РјС‹ (РєР°РґСЂС‹) */
} ATAPI_TOC_TRACK;

/* Р‘СѓС„РµСЂ РґР»СЏ С…СЂР°РЅРµРЅРёСЏ РѕРіР»Р°РІР»РµРЅРёСЏ (РјР°РєСЃРёРјСѓРј 99 С‚СЂРµРєРѕРІ + Lead-Out С‚СЂРµРє) */
typedef struct
{
    unsigned char toc_length_hi; /* Р”Р»РёРЅР° РѕСЃС‚Р°РІС€РёС…СЃСЏ РґР°РЅРЅС‹С… TOC */
    unsigned char toc_length_lo;
    unsigned char first_track;  /* РџРµСЂРІС‹Р№ РґРѕСЃС‚СѓРїРЅС‹Р№ С‚СЂРµРє (РѕР±С‹С‡РЅРѕ 1) */
    unsigned char last_track;   /* РџРѕСЃР»РµРґРЅРёР№ РґРѕСЃС‚СѓРїРЅС‹Р№ С‚СЂРµРє */
    ATAPI_TOC_TRACK tracks[100]; /* РњР°СЃСЃРёРІ С‚СЂРµРєРѕРІ */
} ATAPI_TOC;

/* РЎС‚СЂСѓРєС‚СѓСЂР° РѕС‚РІРµС‚Р° РЅР° РєРѕРјР°РЅРґСѓ READ SUB-CHANNEL */
typedef struct
{
    unsigned char reserved;
    unsigned char audio_status; /* 0x11 - РёРіСЂР°РµС‚, 0x12 - РїР°СѓР·Р°, 0x13 - РіРѕС‚РѕРІРѕ/СЃС‚РѕРї */
    unsigned char data_len_hi;  /* Р”Р»РёРЅР° РѕСЃС‚Р°РІС€РёС…СЃСЏ РґР°РЅРЅС‹С… */
    unsigned char data_len_lo;

    /* sub-channel data format 0x01 */
    unsigned char data_format;
    unsigned char control_adr;
    unsigned char track_number; /* РќРѕРјРµСЂ С‚РµРєСѓС‰РµРіРѕ РёРіСЂР°СЋС‰РµРіРѕ С‚СЂРµРєР°! */
    unsigned char index_number;

    /* Absolute MSF (РѕС‚ РЅР°С‡Р°Р»Р° РґРёСЃРєР°) */
    unsigned char abs_rsv;
    unsigned char abs_m;
    unsigned char abs_s;
    unsigned char abs_f;

    /* Relative MSF (РѕС‚ РЅР°С‡Р°Р»Р° РўР Р•РљРђ) */
    unsigned char rel_rsv;
    unsigned char rel_m; /* РњРёРЅСѓС‚С‹ С‚СЂРµРєР° */
    unsigned char rel_s; /* РЎРµРєСѓРЅРґС‹ С‚СЂРµРєР° */
    unsigned char rel_f; /* Р¤СЂРµР№РјС‹ С‚СЂРµРєР° */
} ATAPI_SUB_CHANNEL;

/* Р“Р»РѕР±Р°Р»СЊРЅР°СЏ РїРµСЂРµРјРµРЅРЅР°СЏ РґР»СЏ С…СЂР°РЅРµРЅРёСЏ С‚РµРєСѓС‰РµР№ РїРѕР·РёС†РёРё */
ATAPI_SUB_CHANNEL cd_pos;
/* Р’С‹РґРµР»СЏРµРј РіР»РѕР±Р°Р»СЊРЅС‹Р№ Р±СѓС„РµСЂ РґР»СЏ РѕРіР»Р°РІР»РµРЅРёСЏ */
ATAPI_TOC cd_toc;

/* РљРѕРјР°РЅРґР° Stop Audio (РћСЃС‚Р°РЅРѕРІРёС‚СЊ РІРѕСЃРїСЂРѕРёР·РІРµРґРµРЅРёРµ) */
const unsigned char cmd_atapi_stop[12] = {0x4E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

unsigned int hddstat, hddcmd, hddhead, hddcylhi, hddcyllo, hddcount, hdderr, hdddatlo, hdddathi;


/* Р“Р»РѕР±Р°Р»СЊРЅС‹Рµ РїРµСЂРµРјРµРЅРЅС‹Рµ РґР»СЏ СѓРїСЂР°РІР»РµРЅРёСЏ РёРЅС‚РµСЂС„РµР№СЃРѕРј */
unsigned char ui_selected_idx = 0;  /* РџРѕРґСЃРІРµС‡РµРЅРЅС‹Р№ РєСѓСЂСЃРѕСЂРѕРј С‚СЂРµРє (РёРЅРґРµРєСЃ РІ РјР°СЃСЃРёРІРµ, 0-based) */
unsigned char ui_scroll_offset = 0; /* РЎРјРµС‰РµРЅРёРµ СЃРєСЂРѕР»Р»РёРЅРіР° СЃРїРёСЃРєР° */

void spaces(unsigned char number)
{
    while (number > 0)
    {
        putchar(' ');
        number--;
    }
}

/* Writing to the console costs a call for every cell. Trust an empty
   notice only after a successful PLAY and until the next notice. */
static unsigned char blank_notice;
void clearStatus(void)
{
    blank_notice=0;
    OS_SETCOLOR(5);
    OS_SETXY(10, 21);
    spaces(60);
    OS_SETXY(10, 21);
}

unsigned char exit_failure;
static unsigned char stop_pending,check_idle;
void init(void)
{
    /* TS-Conf standard IDE, selected before entering this page. */
    hddcmd=hddstat=0xf0; hddhead=0xd0;
    hddcylhi=0xb0; hddcyllo=0x90; hddcount=0x50;
    hdderr=0x30; hdddatlo=0x10; hdddathi=0x11;

    winPos.winH = 10;
    winPos.winW = 60;
    winPos.winX = 10;
    winPos.winY = 5;
    winPos.color = 103;

    statPos.winH = 3;
    statPos.winW = 60;
    statPos.winX = 10;
    statPos.winY = 17;
    statPos.color = 223;

    /* Process-local playback state is zeroed by crt0. */
}

/* Р¤СѓРЅРєС†РёСЏ С‡С‚РµРЅРёСЏ TOC СЃ CD-ROM */
/* TOC is accepted only with a complete, ordered track list and lead-out. */
unsigned long msf_frames(const unsigned char *p);
char readCdToc(char channel) {
    static const unsigned char cmd[12]={0x43,2,0,0,0,0,0,3,0x24,0,0,0};
    unsigned int bytes,expected;
    unsigned char n,i;
    unsigned long prev=0,pos;
    channel;
    memset(&cd_toc,0,sizeof(cd_toc));
    if(!cd_command(cmd,(unsigned char*)&cd_toc,sizeof(cd_toc))) {
        memset(&cd_toc,0,sizeof(cd_toc));return 0;
    }
    bytes=((unsigned int)cd_toc.toc_length_hi<<8)|cd_toc.toc_length_lo;
    if(cd_received<4 || cd_toc.first_track<1 || cd_toc.last_track>99 || cd_toc.first_track>cd_toc.last_track) goto bad;
    n=cd_toc.last_track-cd_toc.first_track+1;
    expected=4+(unsigned int)(n+1)*8;
    if(cd_received<expected || bytes+2!=expected) goto bad;
    for(i=0;i<=n;i++) {
        ATAPI_TOC_TRACK *t=&cd_toc.tracks[i];
        if(t->track_number!=(i==n?0xaa:cd_toc.first_track+i) || t->s>=60 || t->f>=75 || t->m>99) goto bad;
        pos=msf_frames(&t->m);
        if(i && pos<=prev) goto bad;
        prev=pos;
    }
    return 1;
bad:
    cd_error=6;memset(&cd_toc,0,sizeof(cd_toc));return 0;
}
char playTrack(unsigned char num) {
    unsigned char cmd[12]={0x47,0,0,0,0,0,0,0,0,0,0,0};
    unsigned char idx;
    if(num<cd_toc.first_track || num>cd_toc.last_track || !cd_toc.first_track) return 0;
    idx=num-cd_toc.first_track;
    if(cd_toc.tracks[idx].control_adr & 4) return 0;
    memcpy(cmd+3,&cd_toc.tracks[idx].m,3);
    memcpy(cmd+6,&cd_toc.tracks[idx+1].m,3);
    if(!cd_command(cmd,0,0)) return 0;
    memset(&cd_pos,0,sizeof(cd_pos));return 1;
}
char pauseAudio(unsigned char mode) {
    unsigned char cmd[12]={0x4b,0,0,0,0,0,0,0,0,0,0,0};
    cmd[8]=mode?1:0;return cd_command(cmd,0,0);
}
char readCdPosition(char channel) {
    static const unsigned char cmd[12]={0x42,2,0x40,1,0,0,0,0,16,0,0,0};
    ATAPI_SUB_CHANNEL next;
    channel;
    if(!cd_command(cmd,(unsigned char*)&next,sizeof(next)))return 0;
    if(cd_received!=16 || next.data_format!=1 || next.data_len_hi || next.data_len_lo!=12 || next.rel_m>99 || next.rel_s>=60 || next.rel_f>=75)return 0;
    memcpy(&cd_pos,&next,sizeof(next));return 1;
}

/* CD time is always in 1/75-second frames. Round only printed seconds. */
unsigned long msf_frames(const unsigned char *p) {
    return ((unsigned long)p[0]*60+p[1])*75+p[2];
}
void frames_msf(unsigned long value, unsigned char *p) {
    p[2]=value%75; value/=75; p[1]=value%60; p[0]=value/60;
}
unsigned char track_count(void) {
    return cd_toc.first_track?cd_toc.last_track-cd_toc.first_track+1:0;
}
unsigned long track_length(unsigned char idx) {
    return msf_frames(&cd_toc.tracks[idx+1].m)-msf_frames(&cd_toc.tracks[idx].m);
}
static unsigned char completed;
/* Preserve the track's fractional MSF start, including after a seek. */
char playTrackFromFrame(unsigned char num, unsigned long position) {
    unsigned char cmd[12]={0x47,0,0,0,0,0,0,0,0,0,0,0},idx;
    if(!cd_toc.first_track || num<cd_toc.first_track || num>cd_toc.last_track)return 0;
    idx=num-cd_toc.first_track;
    if((cd_toc.tracks[idx].control_adr&4) || position>=track_length(idx))return 0;
    frames_msf(msf_frames(&cd_toc.tracks[idx].m)+position,cmd+3);
    memcpy(cmd+6,&cd_toc.tracks[idx+1].m,3);
    return cd_command(cmd,0,0);
}

/* Virtual coordinates mapped to TS 90x36. Keep fields independent of the drive scheduler.
   Only string literals and bounded decimal fields are needed here. */
typedef unsigned char u8;
typedef unsigned int u16;
static void text(const char *p) {
    while(*p) putchar(*p++);
}
static void pair(u8 n) {
    putchar('0'+n/10);
    putchar('0'+n%10);
}
static void number(u8 n) {
    if(n>9)pair(n);else putchar('0'+n);
}
static void clock_text(u16 s) {
    pair(s/60);putchar(':');pair(s%60);
}
static void message(const char *p) {
    clearStatus();text(p);
}
static const char *drive_name(void) {
    return cd_channel==MASTER?"Master":"Slave";
}
/* Both rows are 72 cells wide. The delimiters never reach the screen. */
static void shortcuts(u8 x,u8 y,const char *p) {
    u8 key=0;
    OS_SETXY(x,y);
    while(*p) {
        if(*p=='|') {key=!key;OS_SETCOLOR(key?69:7);}
        else putchar(*p);
        p++;
    }
}
static u8 full_view,prev_offset,prev_selection;
static u8 prev_track,prev_state,prev_fill,prev_percent,prev_end;
static u16 prev_seconds,track_seconds;
static unsigned long duration;
/* Update the IDE line in place. Master is one cell longer than Slave. */
static void draw_drive(void) {
    OS_SETCOLOR(7);OS_SETXY(10,2);spaces(60);OS_SETXY(10,2);text("IDE: ");
    if(cd_found) {
        text(drive_name());text("  ");text(cd_model);
        spaces((cd_channel==MASTER?40:41)-(u8)strlen(cd_model));
    } else text("no ATAPI CD-ROM found (Master / Slave)");
}
/* Separate TS FAT32 adapter. */
extern u8 pref_load(void);
extern u8 pref_save(u8 enabled);
extern u8 modes_down(void);
/* Mode keys only affect the CD application. AutoPlay keeps its CDP1 flag;
   repeat belongs to the loaded disc and is never written to that file. */
enum { REPEAT_OFF, REPEAT_TRACK, REPEAT_DISC };
static u8 autorun,unsaved,mode_latch,pending,blocked,repeat_mode;
static void mark_repeat(void) {
    OS_SETXY(48,3);OS_SETCOLOR(repeat_mode?68:7);
    text(repeat_mode==REPEAT_TRACK?"Track":repeat_mode?"Disc ":"Off  ");
}
static void forget_repeat(void) {
    if(repeat_mode) {repeat_mode=REPEAT_OFF;mark_repeat();}
}
static void mark_auto(void) {
    OS_SETXY(68,3);OS_SETCOLOR(68);putchar(autorun?251:' ');
}
static void mark_warning(void) {
    OS_SETXY(55,3);OS_SETCOLOR(70);putchar(unsaved?'!':' ');
}
static void toggle_auto(void) {
    u8 before=unsaved;
    autorun^=1;
    mark_auto();
    unsaved=!pref_save(autorun);
    if(before!=unsaved)mark_warning();
    if(unsaved)message("Cannot save CDPLAY.CFG. Session only!");
    else if(before)message("AutoPlay saved.");
}
static void drawStaticScreen(void) {
    OS_CLS(0);
    shortcuts(4,23,"|Up/Down|-Selection  |Enter|-Play  |0-9|(0=10)-Play  |G|-Track#  |Left/Right|-Seek");
    shortcuts(4,24,"|Space|-Pause   |S|-Stop   |T|-Read   |D|-Drive   |E|-Eject   |C|-Close   |Esc/Q|-Quit");
    draw_drive();
    shortcuts(39,3,"|R|-Repeat ");
    mark_repeat();
    shortcuts(56,3,"|A|-AutoPlay [ ]");
    mark_auto();
    if(unsaved)mark_warning();
    full_view=1;
}
static void row(u8 q,u8 n) {
    u8 i=q+ui_scroll_offset;
    ATAPI_TOC_TRACK *t;
    OS_SETXY(10,5+q);
    OS_SETCOLOR(i==ui_selected_idx && i<n?188:winPos.color);
    if(i>=n) {
        spaces(60);
        if(!n && q==4) {OS_SETXY(32,9);text("No tracks loaded");}
        return;
    }
    t=&cd_toc.tracks[i];
    text("    Track ");pair(t->track_number);
    text((t->control_adr&4)?"   [DATA ]":"   [AUDIO]");
    text("    Start ");pair(t->m);putchar(':');pair(t->s);putchar(':');pair(t->f);
    text("    Length ");clock_text(track_length(i)/75);spaces(4);
}
static void draw_range(u8 n) {
    u8 last=ui_scroll_offset+VIEW_HEIGHT;
    if(last>n)last=n;
    OS_SETCOLOR(7);OS_SETXY(10,3);text("Tracks: ");number(n);
    text("   Showing: ");pair(n?cd_toc.first_track+ui_scroll_offset:0);
    putchar('-');pair(n?cd_toc.first_track+last-1:0);spaces(1);
}
static void draw_tracks(void) {
    u8 n=track_count(),q;
    if(full_view || ui_scroll_offset!=prev_offset) {
        draw_range(n);
        for(q=0;q<VIEW_HEIGHT;q++)row(q,n);
    } else if(prev_selection!=ui_selected_idx) {
        row(prev_selection-ui_scroll_offset,n);
        row(ui_selected_idx-ui_scroll_offset,n);
    }
    prev_offset=ui_scroll_offset;prev_selection=ui_selected_idx;
}
/* T/D replace cd_toc. Retain only the visible rows and the next start
   (or lead-out) for comparing the last visible duration. Never play from
   this snapshot. prev_offset/prev_selection refer to the displayed list. */
typedef struct {
    u8 count,first,drive;
    ATAPI_TOC_TRACK rows[VIEW_HEIGHT+1];
} DisplayedList;
static void remember_list(DisplayedList *old) {
    u8 visible;
    old->drive=cd_found?cd_channel:0;
    old->count=track_count();
    old->first=cd_toc.first_track;
    visible=old->count-prev_offset;
    if(visible>VIEW_HEIGHT)visible=VIEW_HEIGHT;
    if(visible)memcpy(old->rows,&cd_toc.tracks[prev_offset],
                       (visible+1)*sizeof(ATAPI_TOC_TRACK));
}
/* Reconcile the old screen with the newly validated TOC, in place.
   load_disc always selects the first track and resets the scroll offset. */
static void refresh_list(const DisplayedList *old) {
    u8 q,n=track_count(),shown=old->count-prev_offset;
    if(old->drive!=cd_channel)draw_drive();
    if(old->count!=n || old->first+prev_offset!=cd_toc.first_track)
        draw_range(n);
    for(q=0;q<VIEW_HEIGHT;q++) {
        if(q<shown && q<n) {
            if((prev_offset+q==prev_selection)==(q==ui_selected_idx)
               && !memcmp(&old->rows[q],&cd_toc.tracks[q],sizeof(ATAPI_TOC_TRACK))
               && !memcmp(&old->rows[q+1].m,&cd_toc.tracks[q+1].m,3))continue;
        } else if(q>=shown && q>=n) {
            /* The empty-disc legend occupies row four even on short discs. */
            if(q!=4 || (!old->count)==(!n))continue;
        }
        row(q,n);
    }
    prev_offset=ui_scroll_offset;prev_selection=ui_selected_idx;
    /* Same track number on another disc may have a different length. */
    if(old->count!=n || old->first!=cd_toc.first_track ||
       (n && duration!=track_length(0)))prev_track=0xff;
    full_view=0;
}
static void drawPlayerStatus(void) {
    u8 tr=set.current_track,state=set.is_paused?2:set.is_playing;
    u8 fill=0,percent=0,from,to,change=full_view || tr!=prev_track;
    u16 sec;
    unsigned long pos;
    if((state==1)!=(prev_state==1) || (full_view && state==1)) {
        OS_SETXY(12,23);OS_SETCOLOR(7);
        text(state==1?"Prev/Next":"Selection");
    }
    if((state==2)!=(prev_state==2) || (full_view && state==2)) {
        OS_SETXY(10,24);OS_SETCOLOR(7);
        text(state==2?"Play ":"Pause");
    }
    OS_SETCOLOR(statPos.color);
    if(change || state!=prev_state) {
        OS_SETXY(12,17);text("Status: ");
        text(state==2?"[PAUSE]  ":state?"[PLAYING]":"[STOPPED]");
        text(" Track: ");pair(tr);text(" / ");pair(cd_toc.last_track);
    }
    if(change) {
        duration=tr?track_length(tr-cd_toc.first_track):0;
        track_seconds=duration/75;
    }
    pos=completed?duration:msf_frames(&cd_pos.rel_m);
    if(pos>duration)pos=duration;
    if(duration) {fill=pos*49/duration;percent=pos*100/duration;}
    sec=pos/75;
    if(change || (completed && !prev_end)) {
        OS_SETXY(12,18);text("Time:   ");clock_text(sec);text(" / ");clock_text(track_seconds);
    } else if(sec!=prev_seconds) {
        OS_SETXY(20,18);clock_text(sec);
    }
    if(full_view) {
        OS_SETXY(12,19);putchar('[');
        OS_SETXY(62,19);text("] ");OS_SETXY(67,19);putchar('%');
        OS_SETXY(13,19);
        for(from=0;from<49;from++)putchar(from<fill?219:'.');
    } else if(fill!=prev_fill) {
        from=prev_fill;to=fill;
        if(fill<prev_fill){from=fill;to=prev_fill;}
        OS_SETXY(13+from,19);
        while(from++<to)putchar(fill>prev_fill?219:'.');
    }
    if(full_view || prev_percent!=percent) {
        OS_SETXY(64,19);
        if(percent==100)text("100%");
        else {spaces(percent<10?2:1);number(percent);}
    }
    prev_track=tr;prev_state=state;prev_seconds=sec;prev_fill=fill;
    prev_percent=percent;prev_end=completed;full_view=0;
}
static u8 entry_active,entry_value,entry_digits;
static u8 sense_code(void);
static u8 media_event(u8 why);
static u8 stop_audio(void) {
    u8 ok=1;
    if(set.is_playing)check_idle=1;
    stop_pending=0;
    if(cd_found && !cd_command(cmd_atapi_stop,0,0)) {
        if(media_event(sense_code()))return 1;
        stop_pending=1; /* PAUSE fallback is not a confirmed STOP. */
        ok=pauseAudio(0);
        if(!ok && media_event(sense_code()))return 1;
    }
    set.is_playing=0;set.is_paused=0;completed=0;
    return ok;
}
static void status_error(const char *p) {
    message(p);text(" (IDE ");text(drive_name());text(", error ");number(cd_error);putchar(')');
}
/* READY is a successful TUR. On CHECK CONDITION consume sense before
   sending another packet. A transport timeout is never proof of removal. */
enum { READY, EMPTY, OPEN, CHANGED, SPINUP, OTHER, LOCKED, UNSUPPORTED };
enum { HAVE, NO_DISC, TRAY_OPEN, OPENING, CLOSING, WAITING, MANUAL };
static u8 media,attempts,misses;
static u8 sense_code(void) {
    static const u8 cmd[12]={3,0,0,0,18};
    u8 data[18],asc,qual,format;
    if(cd_error!=3)return OTHER;
    if(!cd_command(cmd,data,18) || cd_received<8) {cd_error=3;return OTHER;}
    cd_error=3;
    format=data[0]&127;
    if((format==0x70 || format==0x71) && cd_received>=14 && data[7]>=6) {
        asc=data[12];qual=data[13];
    } else if(format==0x72 || format==0x73) {
        asc=data[2];qual=data[3];
    } else return OTHER;
    if(asc==0x3a)return qual==2?OPEN:EMPTY;
    /* A change can also arrive on a manual TOC read. */
    if(asc==0x28) {forget_repeat();return CHANGED;}
    if(asc==4 && qual==1)return SPINUP;
    if(asc==0x53 && qual==2)return LOCKED;
    if(asc==0x20 || asc==0x24)return UNSUPPORTED;
    return OTHER;
}
static u8 drive_ready(void) {
    static const u8 cmd[12]={0};
    if(cd_command(cmd,0,0))return READY;
    return sense_code();
}
static void clear_disc(void) {
    memset(&cd_toc,0,sizeof(cd_toc));memset(&cd_pos,0,sizeof(cd_pos));
    ui_selected_idx=ui_scroll_offset=set.current_track=0;
    set.is_playing=set.is_paused=completed=0;
    check_idle=stop_pending=entry_active=entry_value=entry_digits=misses=pending=blocked=0;
    full_view=1;
}
static void wait_drive(void) {
    media=WAITING;attempts=0;
    message("Waiting for drive...");
}
static void no_disc(u8 why) {
    u8 next=why==OPEN?TRAY_OPEN:NO_DISC;
    if(media==next && !cd_toc.first_track)return;
    forget_repeat();clear_disc();media=next;
    message(next==TRAY_OPEN?"Tray open. C-Close":"No disc. Insert a disc or press T.");
}
static void retry_notice(void) {
    media=MANUAL;
    message("Drive not ready. T-Read / D-Drive");
}
/* Replace the read notice without first blanking the service line. */
static void read_notice(const char *p) {
    blank_notice=0;
    OS_SETCOLOR(5);OS_SETXY(10,21);text(p);spaces(60-(u8)strlen(p));
}
/* Initial/T reads and insertion use this same validated TOC path.
   Retry in the main loop, with keyboard service between packets. */
static void read_disc(void) {
    u8 why;
    read_notice("Reading disc...");
    if(readCdToc(cd_channel)) {
        media=HAVE;set.current_track=cd_toc.first_track;full_view=1;
        pending=autorun && !blocked;
        {u8 i=0;while(i<track_count() && (cd_toc.tracks[i].control_adr&4))i++;
         read_notice(i==track_count()?"Data disc. No audio tracks.":i?"Mixed disc. Select an AUDIO track.":"Disc ready. Enter-Play");}return;
    }
    why=sense_code();
    if(why==OPEN || why==EMPTY){no_disc(why);return;}
    if(why==CHANGED || why==SPINUP || why==OTHER) {
        if(++attempts<4) {media=WAITING;message("Waiting for drive...");return;}
    }
    retry_notice();
}
static void load_disc(void) {
    clear_disc();media=WAITING;attempts=0;
    read_disc();
}
/* A hardware button is outside CDPlay. Discard the old tracks only
   on confirmed removal/change. Only a validated new TOC can arm AutoRun. */
static u8 media_event(u8 why) {
    if(why==OPEN || why==EMPTY) {no_disc(why);return 1;}
    if(why==CHANGED) {
        clear_disc();wait_drive();return 1;
    }
    return 0;
}
static void poll_media(void) {
    u8 why=drive_ready();
    if(media==HAVE) {media_event(why);return;}
    if(media==MANUAL) {
        if(why==OPEN || why==EMPTY || why==CHANGED)media_event(why);
        return;
    }
    if(media==OPENING || media==CLOSING || media==WAITING) {
        if(++attempts>24) {retry_notice();return;}
        if(why==CHANGED){media=WAITING;return;}
        if(why==SPINUP)return;
        if(media==OPENING && why==READY)return;
        if(media==CLOSING && (why==OPEN || why==EMPTY) && attempts<6)return;
        if(why==UNSUPPORTED && attempts>=3 && media!=OPENING) {read_disc();return;}
    }
    if(why==READY) {
        if(media!=WAITING)attempts=0;
        media=WAITING;read_disc();return;
    }
    if(why==CHANGED || why==SPINUP) {wait_drive();return;}
    if(why==OPEN || why==EMPTY)no_disc(why);
}
/* 1Bh, IMMED, LoEj. 02 opens, 03 loads. Packet acceptance does not
   certify the mechanical result. Never wait for the motor under DI. */
static void tray(u8 close) {
    static const u8 allow[12]={0x1e};
    u8 cmd[12]={0x1b,1,0,0,2};
    u8 err,why;
    if(!cd_found) {message("No CD-ROM. T-Read");return;}
    if(close) {
        if(media==HAVE) {
            if(!media_event(drive_ready())) {message("Disc already loaded.");return;}
            if(media==WAITING)return;
        }
        cmd[4]=3;
    } else {
        stop_audio();
        if(!cd_command(allow,0,0))sense_code();
    }
    if(cd_command(cmd,0,0)) {
        forget_repeat();clear_disc();media=close?CLOSING:OPENING;attempts=0;
        message(close?"Closing tray...":"Eject accepted. C-Close");
    } else {
        err=cd_error;why=sense_code();cd_error=err;
        if(!close && why==LOCKED)message("Eject refused: media removal is locked.");
        else if(close && why==UNSUPPORTED)message("Close unsupported. Use drive button / T-Read");
        else if(!media_event(why))status_error(close?"Close failed. T-Read":"Eject failed. T-Read");
    }
}
static void keep_visible(void) {
    if(ui_selected_idx<ui_scroll_offset)ui_scroll_offset=ui_selected_idx;
    if(ui_selected_idx>=ui_scroll_offset+winPos.winH)ui_scroll_offset=ui_selected_idx-winPos.winH+1;
}
static void start_selected(void) {
    unsigned char num=cd_toc.first_track+ui_selected_idx,err;
    if(ui_selected_idx>=track_count())return;
    if(cd_toc.tracks[ui_selected_idx].control_adr&4) {clearStatus();text("Data track: select an AUDIO track.");return;}
    if(playTrack(num)) {
        check_idle=0;set.current_track=num;set.is_playing=1;set.is_paused=0;completed=0;misses=0;
        if(!entry_active && !blank_notice){clearStatus();blank_notice=1;}
    } else {err=cd_error;if(media_event(sense_code()))return;stop_audio();cd_error=err;status_error("Drive did not start CD audio");}
}
/* Search a validated TOC. A backwards step at index 0 becomes 255
   and ends the search; there are at most 99 tracks. No manual wrapping. */
static u8 select_audio(u8 idx, signed char direction) {
    u8 n=track_count();
    while(idx<n) {
        if(!(cd_toc.tracks[idx].control_adr&4)) {ui_selected_idx=idx;keep_visible();return 1;}
        idx+=direction;
    }
    return 0;
}
static u8 adjacent_audio(signed char direction) {
    return select_audio(set.current_track-cd_toc.first_track+direction,direction);
}
static void number_prompt(void) {
    clearStatus();text("Track 1-99: ");
    if(entry_digits)number(entry_value);
    text("_");
    shortcuts(28,21,"|Enter|-Play   |Backspace|-Edit   |Esc|-Cancel");
}
/* Modal keyboard mode, not a blocking loop: drive polling continues. */
static void number_key(unsigned char key) {
    if(key==27) {entry_active=0;clearStatus();return;}
    if(key>='0' && key<='9' && entry_digits<2) {entry_value=entry_value*10+key-'0';entry_digits++;}
    if((key==8 || key==12 || key==127) && entry_digits) {entry_digits--;entry_value/=10;}
    if(key==13) {
        if(entry_digits && entry_value>=cd_toc.first_track && entry_value<=cd_toc.last_track && cd_toc.first_track) {
            entry_active=0;ui_selected_idx=entry_value-cd_toc.first_track;keep_visible();start_selected();return;
        }
        clearStatus();text("No such track. Edit 1-99 or press Esc.");return;
    }
    number_prompt();
}
static void seek_audio(unsigned char forward) {
    unsigned long pos=msf_frames(&cd_pos.rel_m),len=track_length(set.current_track-cd_toc.first_track);
    if(forward) {pos+=1125;if(pos>=len)pos=len-1;}
    else pos=pos>1125?pos-1125:0;
    if(playTrackFromFrame(set.current_track,pos)) {
        frames_msf(pos,&cd_pos.rel_m);set.is_paused=0;completed=0;
    } else if(!media_event(sense_code()))message("Seek failed");
}
static void poll_audio(void) {
    u8 why;
    if(!readCdPosition(cd_channel)) {
        if(media_event(sense_code()))return;
        if(++misses<3)return;
        if(media_event(drive_ready()))return;
        stop_audio();message("Position unavailable. T-Read");return;
    }
    misses=0;
    if(cd_pos.audio_status==0x11 || cd_pos.audio_status==0x12)return;
    /* Do not advance to the next track using stale MSF addresses. */
    why=drive_ready();
    if(media_event(why))return;
    if(cd_pos.audio_status==0x13 && (why==READY || why==UNSUPPORTED)) {
        /* Only the drive's normal end status can repeat. The paused
           cursor can be on an entirely different row, including DATA. */
        if(repeat_mode==REPEAT_TRACK) {
            ui_selected_idx=set.current_track-cd_toc.first_track;
            keep_visible();start_selected();
        } else if(adjacent_audio(1) || (repeat_mode==REPEAT_DISC && select_audio(0,1))) {
            start_selected();
        } else {
            completed=1;set.is_playing=0;set.is_paused=0;
            ui_selected_idx=set.current_track-cd_toc.first_track;keep_visible();
        }
    } else {
        set.is_playing=0;set.is_paused=0;completed=0;
        message("CD audio stopped. T-Read");
    }
}
void runVisualPlayer(void) {
    DisplayedList old;
    u8 saved=0,key,n,redraw=1,other,last_key=0,last_tray=0,refresh=0,between=0,period=25;
    u16 timer,key_time=0,now,monitor,tray_time=0;
    autorun=pref_load();
    if(autorun>1){unsaved=1;autorun=0;}
    drawStaticScreen();message("Looking for ATAPI CD-ROM: Master / Slave...");
    cd_discover();draw_drive();
    if(cd_found)load_disc();
    else message("No drive. Press T to scan again.");
    timer=monitor=time();
    for(;;) {
        n=track_count();
        /* During a transient retry the old rows remain visible but the
           real TOC is empty. A confirmed absence clears stale rows at once. */
        if((redraw || full_view) && (!refresh || media!=WAITING)) {
            if(refresh) {refresh_list(&old);refresh=0;}
            else draw_tracks();
            drawPlayerStatus();redraw=0;
        }
        /* Finish the in-place TOC refresh at offset zero, then let
           the usual track/scroll code select AUDIO, even beyond row 10. */
        if(pending) {
            /* Exit queued while the drive was reading takes priority over
               AutoRun. Keep other keys for the normal input path. */
            saved=OS_GETKEY();
            if(saved==27 || saved=='q' || saved=='Q')break;
            pending=0;
            if(select_audio(0,1)) {
                start_selected();
                if(media==WAITING)blocked=1; /* PLAY rejected, medium changed */
                timer=time();redraw=1;continue;
            } else message("No AUDIO tracks on disc.");
        }
        key=saved?saved:OS_GETKEY();saved=0;now=time();
        if(mode_latch && !key)mode_latch&=modes_down();
        if(entry_active && key!='q' && key!='Q') {
            if(key) {number_key(key);redraw=1;}
            key=0;
        } else {
            if(key>=248 && key<=251 && key==last_key && (u16)(now-key_time)<12)key=0;
            if(key) {last_key=key;key_time=now;}
        }
        if(key==27 || key=='q' || key=='Q')break;
        if((key=='a' || key=='A') && !(mode_latch&1)){mode_latch|=1;toggle_auto();}
        if((key=='r' || key=='R') && !(mode_latch&8)) {
            mode_latch|=8;
            if(++repeat_mode>REPEAT_DISC)repeat_mode=REPEAT_OFF;
            mark_repeat();
        }
        if(key==31) {refresh=0;drawStaticScreen();redraw=1;}
        if(key=='d' || key=='D') {
            if(!refresh)remember_list(&old);
            if(!stop_audio() || stop_pending){message("Stop failed. Drive kept.");continue;}
            other=cd_channel==MASTER?SLAVE:MASTER;
            if(cd_probe(other)) {forget_repeat();cd_found=1;refresh=1;load_disc();}
            else message(cd_found?"No CD-ROM on other IDE channel. Drive kept.":"No drive. Press T to scan again.");
            redraw=1;monitor=now;continue;
        }
        if(key=='t' || key=='T') {
            if(!refresh)remember_list(&old);
            if(!stop_audio() || stop_pending){message("Stop failed. Press S to retry.");continue;}
            if(!cd_found)cd_discover();
            if(cd_found) {refresh=1;load_disc();}
            else message("No drive. Press T to scan again.");
            redraw=1;monitor=now;continue;
        }
        if(key=='e' || key=='E' || key=='c' || key=='C') {
            /* Update the repeat guard even for a rejected repeat. */
            key|=32;
            if(key!=last_tray || (u16)(now-tray_time)>=50) {
                tray(key=='c');redraw=1;monitor=now;
            }
            last_tray=key;tray_time=now;key=0;
        }
        if(key=='s' || key=='S') {if(!stop_audio())status_error("Stop failed");
            if(media==WAITING || media==CLOSING)blocked=1;
            redraw=1;}
        if((key==' ' || key=='p' || key=='P') && set.is_playing) {
            if(pauseAudio(set.is_paused))set.is_paused=!set.is_paused;
            else if(!media_event(sense_code()))message("Pause/resume failed");
            redraw=1;
        }
        if(n) {
            if(key=='g' || key=='G') {entry_active=1;entry_value=0;entry_digits=0;number_prompt();}
            if(key==250 || key==249 || key=='b' || key=='B') {
                signed char direction=key==250?-1:1;
                if(set.is_playing && !set.is_paused) {if(adjacent_audio(direction))start_selected();}
                else if(direction<0) {if(ui_selected_idx)ui_selected_idx--;}
                else if(ui_selected_idx+1<n)ui_selected_idx++;
                keep_visible();redraw=1;timer=now;
            }
            if(key==13) {start_selected();redraw=1;timer=now;}
            /* G consumes digits above. Here 0 means TOC number 10, not row 10. */
            if(key>='0' && key<='9') {
                u8 track=key=='0'?10:key-'0';
                if(track>=cd_toc.first_track && track<=cd_toc.last_track) {
                    u8 idx=track-cd_toc.first_track;
                    if(key!='0' || !(cd_toc.tracks[idx].control_adr&4)) {
                        ui_selected_idx=idx;keep_visible();start_selected();redraw=1;timer=now;
                    }
                }
            }
        }
        if(set.is_playing && (key==248 || key==251 || key=='<' || key=='>')) {
            seek_audio(key==251 || key=='>');redraw=1;timer=now;
        }
        if(!between && cd_found && (u16)(now-monitor)>=(media==CLOSING || media==OPENING || media==WAITING?25:50)) {
            monitor=now;poll_media();
            /* Do not chain two independent drive polls without checking
               the keyboard. Limit to one extra pass even on a slow drive. */
            if(set.is_playing && !set.is_paused && (u16)(now-timer)>=period) {
                between=1;continue;
            }
        }
        between=0;
        if(set.is_playing && !set.is_paused && (u16)(now-timer)>=period) {
            timer=now;poll_audio();redraw=1;
            /* With repeat enabled, aim one status query just past the
               estimated end (75 CD frames / 50 OS ticks). Never infer
               completion from elapsed time. A stale position, an error
               or an early query falls back to the normal cadence. */
            if(period==25 && repeat_mode && !misses && cd_pos.audio_status==0x11) {
                unsigned long left=duration-msf_frames(&cd_pos.rel_m);
                if(left<=38)period=(u8)left-(u8)left/3+3;
            } else period=25;
            if(entry_active && full_view)number_prompt();
        }
        YIELD();
    }
    /* Do not poll, change media or auto-advance while closing. A drive
       may accept STOP before its audio state actually becomes idle.
       A failed STOP only silenced via PAUSE gets one bounded retry. */
    if(cd_found && (set.is_playing || stop_pending || check_idle)) {
        for(n=2;n;n--) {
            stop_audio();
            if(!cd_found || media!=HAVE)return;
            YIELD();
            if(readCdPosition(cd_channel)) {
                if(cd_pos.audio_status==0x13 || cd_pos.audio_status==0x15)return;
            } else {
                other=sense_code();
                if(media_event(other))return;
            }
        }
        exit_failure=1;
    }
}
int main(void) {
    init();runVisualPlayer();return 0;
}
