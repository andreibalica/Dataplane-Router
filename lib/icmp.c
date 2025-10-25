#include "icmp.h"
#include <arpa/inet.h>
#include <string.h>

static void build_ethernet_header(struct ether_hdr *eth_hdr,
                                  const uint8_t *dest_mac, int interface) {
  get_interface_mac(interface, eth_hdr->ethr_shost);
  memcpy(eth_hdr->ethr_dhost, dest_mac, MAC_SIZE);
  eth_hdr->ethr_type = htons(IPv4);
}

static void build_ip_header(struct ip_hdr *ip_hdr, uint32_t saddr,
                            uint32_t daddr, uint16_t total_len) {
  ip_hdr->ver = 4;
  ip_hdr->ihl = 5;
  ip_hdr->tos = 0;
  ip_hdr->tot_len = htons(total_len);
  ip_hdr->id = htons(4);
  ip_hdr->frag = 0;
  ip_hdr->ttl = DEFAULT_TTL;
  ip_hdr->proto = 1;
  ip_hdr->checksum = 0;
  ip_hdr->source_addr = saddr;
  ip_hdr->dest_addr = daddr;

  ip_hdr->checksum = htons(checksum((uint16_t *)ip_hdr, sizeof(struct ip_hdr)));
}

static void build_icmp_header(struct icmp_hdr *icmp_hdr, uint8_t type,
                              uint8_t code, uint16_t id, uint16_t seq) {
  icmp_hdr->mtype = type;
  icmp_hdr->mcode = code;
  icmp_hdr->check = 0;

  if (type == ICMP_ECHO_REPLY || type == ICMP_ECHO_REQUEST) {
    icmp_hdr->un_t.echo_t.id = htons(id);
    icmp_hdr->un_t.echo_t.seq = htons(seq);
  }
}

void send_icmp(uint32_t daddr, uint32_t saddr, uint8_t type, uint8_t code,
               int interface, uint16_t id, uint16_t seq, char *payload,
               int payload_len) {

  char buf[MAX_PACKET_LEN];
  struct ether_hdr *eth_hdr = (struct ether_hdr *)buf;
  struct ip_hdr *ip_hdr = (struct ip_hdr *)(buf + sizeof(struct ether_hdr));
  struct icmp_hdr *icmp_hdr =
      (struct icmp_hdr *)(buf + sizeof(struct ether_hdr) +
                          sizeof(struct ip_hdr));

  struct arp_table_entry *dest_mac = get_arp_entry(arp, daddr);
  if (dest_mac == NULL)
    return;

  build_ethernet_header(eth_hdr, dest_mac->mac, interface);

  build_ip_header(ip_hdr, saddr, daddr,
                  sizeof(struct ip_hdr) + sizeof(struct icmp_hdr) +
                      payload_len);

  build_icmp_header(icmp_hdr, type, code, id, seq);

  if (payload && payload_len > 0)
    memcpy(buf + ICMP_DATA_OFFSET, payload, payload_len);

  icmp_hdr->check = 0;
  icmp_hdr->check = htons(
      checksum((uint16_t *)icmp_hdr, sizeof(struct icmp_hdr) + payload_len));

  send_to_link(ICMP_DATA_OFFSET + payload_len, buf, interface);
}

void send_icmp_echo_reply(struct ip_hdr *ip_received,
                          struct icmp_hdr *icmp_received, int interface,
                          int icmp_data_len) {

  char *icmp_data = (char *)(icmp_received + 1);

  send_icmp(ip_received->source_addr, ip_received->dest_addr, ICMP_ECHO_REPLY,
            0, interface, ntohs(icmp_received->un_t.echo_t.id),
            ntohs(icmp_received->un_t.echo_t.seq), icmp_data, icmp_data_len);
}

static void build_error_payload(char *payload, struct ip_hdr *ip_received) {
  memcpy(payload, ip_received, sizeof(struct ip_hdr));
  memcpy(payload + sizeof(struct ip_hdr), (char *)(ip_received + 1),
         ICMP_IP_DATA_LEN);
}

void send_icmp_time_exceeded(struct ip_hdr *ip_received, int interface) {
  char payload[sizeof(struct ip_hdr) + ICMP_IP_DATA_LEN];

  build_error_payload(payload, ip_received);

  uint32_t our_ip = inet_addr(get_interface_ip(interface));

  send_icmp(ip_received->source_addr, our_ip, ICMP_TIME_EXCEED,
            ICMP_CODE_TTL_EXPIRED, interface, 0, 0, payload, sizeof(payload));
}

void send_icmp_dest_unreachable(struct ip_hdr *ip_received, int interface) {
  char payload[sizeof(struct ip_hdr) + ICMP_IP_DATA_LEN];

  build_error_payload(payload, ip_received);

  uint32_t our_ip = inet_addr(get_interface_ip(interface));

  send_icmp(ip_received->source_addr, our_ip, ICMP_DEST_UNREACH,
            ICMP_CODE_NET_UNREACH, interface, 0, 0, payload, sizeof(payload));
}
