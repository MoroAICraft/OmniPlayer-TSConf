#ifndef CDPLAY_TRANSPORT_H
#define CDPLAY_TRANSPORT_H
#define MASTER 0xa0
#define SLAVE 0xb0
extern unsigned char cd_channel, cd_found, cd_packet_bytes, cd_error;
extern unsigned int cd_received;
extern char cd_model[41];
/* No bus reset, ATA writes, or filesystem operations are used here. */
unsigned char cd_probe(unsigned char channel);
unsigned char cd_discover(void);
unsigned char cd_command(const unsigned char *packet, unsigned char *data, unsigned int capacity);
#endif
