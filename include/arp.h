#ifndef _ARP_H_
#define _ARP_H_

#include "lib.h"
#include "protocols.h"
#include "queue.h"

typedef struct Packet_Info {
  char buf[MAX_PACKET_LEN];
  size_t len;
  uint32_t next_hop;
  int interface;
} * Packet_Info;

typedef struct Arp {
  struct arp_table_entry *table;
  int table_size;
  queue packets_queue;
} * Arp;

extern int is_packet_for_router(uint32_t dest_ip);

Arp init_arp();

void send_arp_request(uint32_t target_ip, int interface);

void send_arp_reply(struct arp_hdr *arp_request, int interface);

void process_arp_packet(Arp arp, char *buf, size_t len, int interface);

void queue_packet(Arp arp, char *buf, size_t len, uint32_t next_hop,
					 int interface);

void process_queued_packets(Arp arp);

void free_arp(Arp arp);

#endif /* _ARP_H_ */