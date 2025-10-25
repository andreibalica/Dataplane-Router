#include "arp.h"
#include "icmp.h"
#include "lib.h"
#include "protocols.h"
#include "queue.h"
#include "trie.h"
#include <arpa/inet.h>
#include <string.h>

struct route_table_entry *rtable;
int rtable_size;

Arp arp;
Trie trie;

int is_packet_for_router(uint32_t dest_ip) {
  for (int i = 0; i < ROUTER_NUM_INTERFACES; i++) {
    char *ip_interface = get_interface_ip(i);
    uint32_t ip_if = inet_addr(ip_interface);
    if (dest_ip == ip_if)
      return 1;
  }
  return 0;
}

void init_router(char *rtable_file) {
  rtable = malloc(sizeof(struct route_table_entry) * MAX_ENTRIES_ROUTE);
  rtable_size = read_rtable(rtable_file, rtable);
  arp = init_arp();
  trie = init_trie(rtable, rtable_size);
}

int should_process_packet(struct ether_hdr *eth_hdr, int interface) {
  uint8_t interface_mac[MAC_SIZE];
  get_interface_mac(interface, interface_mac);

  uint16_t is_my_mac =
      (memcmp(eth_hdr->ethr_dhost, interface_mac, MAC_SIZE) == 0);
  uint16_t is_broadcast =
      (memcmp(eth_hdr->ethr_dhost, BROADCAST_MAC, MAC_SIZE) == 0);

  return is_my_mac || is_broadcast;
}

void process_icmp_for_router(struct ip_hdr *ip_header, int interface) {
  struct icmp_hdr *icmp_header =
      (struct icmp_hdr *)((char *)ip_header + sizeof(struct ip_hdr));

  if (icmp_header->mtype == ICMP_ECHO_REQUEST) {
    int icmp_data_len = ntohs(ip_header->tot_len) - sizeof(struct ip_hdr) -
                        sizeof(struct icmp_hdr);
    send_icmp_echo_reply(ip_header, icmp_header, interface, icmp_data_len);
  }
}

void process_ipv4_packet(char *buf, size_t packet_len, int interface) {
  struct ether_hdr *eth_hdr = (struct ether_hdr *)buf;
  struct ip_hdr *ip_header = (struct ip_hdr *)(buf + sizeof(struct ether_hdr));

  if (is_packet_for_router(ip_header->dest_addr)) {
    if (ip_header->proto == ICMP)
      process_icmp_for_router(ip_header, interface);
    return;
  }

  uint16_t ip_checksum_invalid =
      checksum((uint16_t *)ip_header, sizeof(struct ip_hdr));
  if (ip_checksum_invalid) {
    printf("Checksum error\n");
    return;
  }

  if (ip_header->ttl <= 1) {
    printf("TTL < 1\n");
    send_icmp_time_exceeded(ip_header, interface);
    return;
  }

  ip_header->ttl--;
  ip_header->checksum = 0;
  ip_header->checksum =
      htons(checksum((uint16_t *)ip_header, sizeof(struct ip_hdr)));

  struct route_table_entry *best_route =
      get_best_route_trie(trie, ip_header->dest_addr);
  if (best_route == NULL) {
    printf("No route found\n");
    send_icmp_dest_unreachable(ip_header, interface);
    return;
  }

  struct arp_table_entry *next_hop_mac =
      get_arp_entry(arp, best_route->next_hop);

  if (next_hop_mac == NULL) {
    queue_packet(arp, buf, packet_len, best_route->next_hop,
                 best_route->interface);
    send_arp_request(best_route->next_hop, best_route->interface);
  } else {
    memcpy(eth_hdr->ethr_dhost, next_hop_mac->mac, MAC_SIZE);
    get_interface_mac(best_route->interface, eth_hdr->ethr_shost);
    send_to_link(packet_len, buf, best_route->interface);
  }
}

void free_router() {
  free_trie(trie);
  free_arp(arp);
  free(rtable);
}

int main(int argc, char *argv[]) {
  char buf[MAX_PACKET_LEN];

  // Do not modify this line
  init(argv + 2, argc - 2);

  init_router(argv[1]);

  while (1) {

    size_t interface;
    size_t packet_len;

    interface = recv_from_any_link(buf, &packet_len);

    if (packet_len < sizeof(struct ether_hdr)) {
      printf("Packet too small\n");
      continue;
    }

    struct ether_hdr *eth_hdr = (struct ether_hdr *)buf;

    if (!should_process_packet(eth_hdr, interface))
      continue;

    if (eth_hdr->ethr_type == ntohs(IPv4))
      process_ipv4_packet(buf, packet_len, interface);
    else if (eth_hdr->ethr_type == ntohs(ARP))
      process_arp_packet(arp, buf, packet_len, interface);
    else {
      printf("Unknown packet type\n");
      continue;
    }
  }

  free_router();

  return 0;
}