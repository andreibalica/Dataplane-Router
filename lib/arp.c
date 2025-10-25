#include "arp.h"
#include "queue.h"
#include <arpa/inet.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ARP_HW_TYPE_ETHERNET 1
#define ARP_REQUEST 1
#define ARP_REPLY 2

Arp init_arp() {
  Arp arp = malloc(sizeof(Arp));
  arp->table = malloc(sizeof(struct arp_table_entry) * MAX_ENTRIES_ARP);
  arp->table_size = 0;
  arp->packets_queue = create_queue();
  return arp;
}

struct arp_table_entry *get_arp_entry(Arp arp, uint32_t ip) {
  for (int i = 0; i < arp->table_size; i++) {
    if (arp->table[i].ip == ip) {
      return &arp->table[i];
    }
  }
  return NULL;
}

void add_arp_entry(Arp arp, uint32_t ip, uint8_t mac[MAC_SIZE]) {

  struct arp_table_entry *existing = get_arp_entry(arp, ip);
  if (existing) {
    memcpy(existing->mac, mac, MAC_SIZE);
    return;
  }

  if (arp->table_size < MAX_ENTRIES_ARP) {
    arp->table[arp->table_size].ip = ip;
    memcpy(arp->table[arp->table_size].mac, mac, MAC_SIZE);
    arp->table_size++;
  }
}

static void build_ethernet_header(struct ether_hdr *eth_hdr, int interface,
                                  const uint8_t *dest_mac) {
  get_interface_mac(interface, eth_hdr->ethr_shost);
  if (dest_mac)
    memcpy(eth_hdr->ethr_dhost, dest_mac, MAC_SIZE);
  else
    memcpy(eth_hdr->ethr_dhost, BROADCAST_MAC, MAC_SIZE);
  eth_hdr->ethr_type = htons(ARP);
}

static void build_arp_header(struct arp_hdr *arp_hdr, uint16_t opcode) {
  arp_hdr->hw_type = htons(ARP_HW_TYPE_ETHERNET);
  arp_hdr->proto_type = htons(IPv4);
  arp_hdr->hw_len = MAC_SIZE;
  arp_hdr->proto_len = IPv4_ADDR_LEN;
  arp_hdr->opcode = htons(opcode);
}

void send_arp_request(uint32_t target_ip, int interface) {
  char buf[MAX_PACKET_LEN];
  struct ether_hdr *eth_hdr = (struct ether_hdr *)buf;
  struct arp_hdr *arp_header =
      (struct arp_hdr *)(buf + sizeof(struct ether_hdr));

  build_ethernet_header(eth_hdr, interface, NULL);

  build_arp_header(arp_header, ARP_REQUEST);

  get_interface_mac(interface, arp_header->shwa);
  arp_header->sprotoa = inet_addr(get_interface_ip(interface));

  memset(arp_header->thwa, 0, MAC_SIZE);
  arp_header->tprotoa = target_ip;

  send_to_link(sizeof(struct ether_hdr) + sizeof(struct arp_hdr), buf,
               interface);
}

void send_arp_reply(struct arp_hdr *arp_request, int interface) {
  char buf[MAX_PACKET_LEN];
  struct ether_hdr *eth_hdr = (struct ether_hdr *)buf;
  struct arp_hdr *arp_header =
      (struct arp_hdr *)(buf + sizeof(struct ether_hdr));

  build_ethernet_header(eth_hdr, interface, arp_request->shwa);

  build_arp_header(arp_header, ARP_REPLY);

  get_interface_mac(interface, arp_header->shwa);
  arp_header->sprotoa = arp_request->tprotoa;

  memcpy(arp_header->thwa, arp_request->shwa, MAC_SIZE);
  arp_header->tprotoa = arp_request->sprotoa;

  send_to_link(sizeof(struct ether_hdr) + sizeof(struct arp_hdr), buf,
               interface);
}

void process_arp_packet(Arp arp, char *buf, size_t len, int interface) {
  struct ether_hdr *eth_hdr = (struct ether_hdr *)buf;
  struct arp_hdr *arp_header =
      (struct arp_hdr *)(buf + sizeof(struct ether_hdr));

  if (eth_hdr->ethr_type != ntohs(ARP))
    return;

  char *interface_ip_str = get_interface_ip(interface);
  uint32_t interface_ip = inet_addr(interface_ip_str);

  if (ntohs(arp_header->opcode) == ARP_REQUEST) {
    if (arp_header->tprotoa == interface_ip) {
      add_arp_entry(arp, arp_header->sprotoa, arp_header->shwa);
      send_arp_reply(arp_header, interface);
    }
  } else if (ntohs(arp_header->opcode) == ARP_REPLY) {
    add_arp_entry(arp, arp_header->sprotoa, arp_header->shwa);
    process_queued_packets(arp);
  } else {
    printf("Unknown ARP\n");
  }
}

Packet_Info create_packet(char *buf, size_t len, uint32_t next_hop,
                          int interface) {
  Packet_Info packet = malloc(sizeof(struct Packet_Info));
  memcpy(packet->buf, buf, len);
  packet->len = len;
  packet->next_hop = next_hop;
  packet->interface = interface;
  return packet;
}

void queue_packet(Arp arp, char *buf, size_t len, uint32_t next_hop,
                  int interface) {
  Packet_Info packet = create_packet(buf, len, next_hop, interface);
  queue_enq(arp->packets_queue, packet);
}

void process_queued_packets(Arp arp) {
  queue temp_queue = create_queue();
  int processed = 0;

  while (!queue_empty(arp->packets_queue)) {
    Packet_Info packet = (Packet_Info)queue_deq(arp->packets_queue);
    struct arp_table_entry *next_hop_mac = get_arp_entry(arp, packet->next_hop);

    if (next_hop_mac != NULL) {
      struct ether_hdr *eth_hdr = (struct ether_hdr *)packet->buf;
      memcpy(eth_hdr->ethr_dhost, next_hop_mac->mac, MAC_SIZE);
      get_interface_mac(packet->interface, eth_hdr->ethr_shost);

      send_to_link(packet->len, packet->buf, packet->interface);
      free(packet);
      processed++;
    } else {
      queue_enq(temp_queue, packet);
      send_arp_request(packet->next_hop, packet->interface);
    }
  }

  while (!queue_empty(temp_queue))
    queue_enq(arp->packets_queue, queue_deq(temp_queue));
  free(temp_queue);
}

void free_arp(Arp arp) {
  if (arp == NULL)
    return;

  free(arp->table);
  free_queue(arp->packets_queue);
  free(arp);
}