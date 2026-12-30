#include "host.h"
#include "transport.h"
extern unsigned int hddstat, hddcmd, hddhead, hddcylhi, hddcyllo, hddcount, hdderr, hdddatlo, hdddathi;
unsigned char cd_channel, cd_found, cd_packet_bytes, cd_error;
unsigned int cd_received;
char cd_model[41];
static unsigned char id[512];

/* Whole task-file transactions are atomic against NedoOS's frame scheduler.
   Every poll/phase/data loop has a bound; retries and keyboard handling happen
   with interrupts enabled, outside the transaction. No common IDE SRST. */
static unsigned char ready(unsigned char check_error) {
    unsigned int n=65535u;
    unsigned char s;
    do {
        s=input(hddstat);
        /* ATAPI need not set DRDY; status 00 can be a valid completion. */
        if(s==255) { cd_error=1; return 255; }
        if(!(s&0x80)) {
            if(check_error && (s&0x21)) { cd_error=3; return 255; }
            return s;
        }
    } while(--n);
    cd_error=2; return 255;
}
static void select_device(unsigned char channel) {
    unsigned char n;
    output(hddhead,channel);
    /* >=400 ns settle even at the highest supported Z80 clock. */
    for(n=0;n<4;n++) input(hddstat);
}
unsigned char cd_probe(unsigned char channel) {
    unsigned int i;
    unsigned char s, ok=0;
    cd_error=0;
    disable_interrupt();
    /* IDENTIFY PACKET DEVICE is an ATA identification command; an ATA HDD
       rejects it with ABRT. No PACKET or audio command goes to an HDD. */
    s=input(hddstat);
    if((s!=255) && (s&0x88)) { cd_error=2; goto done; }
    select_device(channel);
    s=ready(0);
    if(s==255 || (s&8)) goto done;
    output(hddcmd,0xa1);
    s=ready(1);
    if(s==255 || !(s&8)) goto done;
    for(i=0;i<512;i+=2) {
        id[i]=input(hdddatlo); id[i+1]=input(hdddathi);
    }
    s=ready(1);
    if(s==255 || (s&8)) goto done;
    /* word 0: ATAPI, peripheral type 5 (CD/DVD), 12/16 byte packets. */
    if((id[1]&0xc0)!=0x80 || (id[1]&0x1f)!=5 || (id[0]&3)>1) {
        cd_error=7; goto done;
    }
    cd_channel=channel; cd_packet_bytes=(id[0]&1)?16:12;
    for(i=0;i<40;i++) {
        s=id[54+(i^1)]; cd_model[i]=(s>=32 && s<127)?s:' ';
    }
    cd_model[40]=0;
    ok=1;
done:
    enable_interrupt();
    return ok;
}
unsigned char cd_discover(void) {
    cd_found=0;
    if(cd_probe(MASTER)) { cd_found=1; return 1; }
    YIELD();
    if(cd_probe(SLAVE)) { cd_found=1; return 1; }
    cd_model[0]=0; return 0;
}
unsigned char cd_command(const unsigned char *packet, unsigned char *data, unsigned int capacity) {
    unsigned char s,reason,i,phase,lo,hi,ok=0;
    unsigned int bytes,offset;
    cd_received=0; cd_error=0;
    if(!cd_found) {cd_error=1;return 0;}
    disable_interrupt();
    select_device(cd_channel);
    s=ready(0);
    if(s==255 || (s&8)) {cd_error=2;goto done;}
    output(hdderr,0); /* PIO, no DMA, no overlap. */
    output(hddcyllo,0); output(hddcylhi,8); /* 2048-byte phase limit */
    output(hddcmd,0xa0);
    s=ready(1);
    if(s==255) goto done;
    if(!(s&8) || (input(hddcount)&3)!=1) {cd_error=4;goto done;}
    for(i=0;i<cd_packet_bytes;i+=2) {
        hi=(i<12)?packet[i+1]:0;lo=(i<12)?packet[i]:0;
        output(hdddathi,hi);output(hdddatlo,lo);
    }
    /* Full command completion is checked, not just packet acceptance. */
    for(phase=0;phase<8;phase++) {
        s=ready(1);
        if(s==255) goto done;
        reason=input(hddcount)&3;
        if(!(s&8)) {
            if(reason!=3) {cd_error=4;goto done;}
            ok=1;goto done;
        }
        if(reason!=2) {cd_error=4;goto done;}
        bytes=input(hddcyllo);bytes|=(unsigned int)input(hddcylhi)<<8;
        if(!bytes || bytes>2048) {cd_error=5;goto done;}
        for(offset=0;offset<bytes;offset+=2) {
            lo=input(hdddatlo);hi=input(hdddathi);
            if(cd_received<capacity) data[cd_received]=lo;
            cd_received++;
            if(offset+1<bytes) {
                if(cd_received<capacity) data[cd_received]=hi;
                cd_received++;
            }
        }
        /* Any harmless excess bytes are drained, never copied out of bounds. */
    }
    cd_error=5;
done:
    enable_interrupt();
    return ok;
}
