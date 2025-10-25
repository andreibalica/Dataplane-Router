#ifndef _ICMP_H_
#define _ICMP_H_

#include "arp.h"
#include "lib.h"
#include "protocols.h"

extern Arp arp;
extern struct arp_table_entry *get_arp_entry(Arp arp, uint32_t ip);

#define ICMP_ECHO_REPLY 0
#define ICMP_DEST_UNREACH 3
#define ICMP_ECHO_REQUEST 8
#define ICMP_TIME_EXCEED 11

#define ICMP_CODE_NET_UNREACH 0
#define ICMP_CODE_TTL_EXPIRED 0

#define ICMP_DATA_OFFSET                                                       \
  (sizeof(struct ether_hdr) + sizeof(struct ip_hdr) + sizeof(struct icmp_hdr))
#define ICMP_IP_DATA_LEN 8
#define DEFAULT_TTL 64

void send_icmp(uint32_t daddr, uint32_t saddr, uint8_t type, uint8_t code,
               int interface, uint16_t id, uint16_t seq, char *payload,
               int payload_len);

void send_icmp_echo_reply(struct ip_hdr *ip_received,
                          struct icmp_hdr *icmp_received, int interface,
                          int icmp_data_len);

void send_icmp_time_exceeded(struct ip_hdr *ip_received, int interface);

void send_icmp_dest_unreachable(struct ip_hdr *ip_received, int interface);

#endif /* _ICMP_H_ */